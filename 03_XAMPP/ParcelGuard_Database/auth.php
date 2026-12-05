<?php
require __DIR__ . '/common.php';
header('Cache-Control: no-store');
header('Content-Type: application/json; charset=utf-8');

function auth_input(): array {
    $raw = file_get_contents('php://input');
    $data = json_decode($raw ?: '{}', true);
    return is_array($data) ? $data : [];
}
function auth_session_user(string $token): ?array {
    if (!preg_match('/^[a-f0-9]{64}$/i', $token)) return null;
    $p = db();
    $q = $p->prepare('SELECT u.id,u.name,u.surname,u.email,u.username,s.id AS session_id FROM auth_sessions s JOIN users u ON u.id=s.user_id WHERE s.token_hash=? AND s.expires_at>NOW() LIMIT 1');
    $q->execute([hash('sha256', strtolower($token))]);
    $user = $q->fetch();
    if (!$user) return null;
    $p->prepare('UPDATE auth_sessions SET last_seen_at=NOW() WHERE id=?')->execute([$user['session_id']]);
    return ['id'=>(int)$user['id'],'name'=>$user['name'],'surname'=>$user['surname'],'email'=>$user['email'],'username'=>$user['username']];
}
function auth_create_session(int $userId): array {
    $p = db();
    $token = bin2hex(random_bytes(32));
    $expires = date('Y-m-d H:i:s', time() + 43200);
    $q = $p->prepare('INSERT INTO auth_sessions(user_id,token_hash,created_at,expires_at,last_seen_at) VALUES(?,?,NOW(),?,NOW())');
    $q->execute([$userId,hash('sha256',$token),$expires]);
    return ['token'=>$token,'expires_at'=>$expires];
}

$action = strtolower((string)($_GET['action'] ?? ''));
try {
    $p = db();

    if ($action === 'register') {
        if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') respond(['message'=>'Use POST to register.'],405);
        $d = auth_input();
        $name = trim((string)($d['name'] ?? ''));
        $surname = trim((string)($d['surname'] ?? ''));
        $email = strtolower(trim((string)($d['email'] ?? '')));
        $username = trim((string)($d['username'] ?? ''));
        $password = (string)($d['password'] ?? '');
        $confirm = (string)($d['confirm_password'] ?? '');

        if ($name==='' || $surname==='' || $email==='' || $username==='' || $password==='' || $confirm==='') respond(['message'=>'Please complete all six required fields.'],422);
        if (!filter_var($email,FILTER_VALIDATE_EMAIL) || strlen($email)>190) respond(['message'=>'Please enter a valid email address.'],422);
        if (!preg_match('/^[A-Za-z0-9_.-]{3,32}$/',$username)) respond(['message'=>'Username must be 3–32 characters and use only letters, numbers, dot, underscore, or hyphen.'],422);
        if (strlen($password)<8) respond(['message'=>'Password must contain at least 8 characters.'],422);
        if (!hash_equals($password,$confirm)) respond(['message'=>'Password and Confirm Password do not match.'],422);

        $q=$p->prepare('INSERT INTO users(name,surname,email,username,password_hash) VALUES(?,?,?,?,?)');
        try {
            $q->execute([$name,$surname,$email,$username,password_hash($password,PASSWORD_DEFAULT)]);
        } catch (PDOException $e) {
            if ((string)$e->getCode()==='23000') respond(['message'=>'That email or username is already registered.'],409);
            throw $e;
        }
        respond(['ok'=>true,'message'=>'Registration successful. You can now log in.','username'=>$username]);
    }

    if ($action === 'login') {
        if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') respond(['message'=>'Use POST to log in.'],405);
        $d=auth_input();
        $login=trim((string)($d['login'] ?? ''));
        $password=(string)($d['password'] ?? '');
        if ($login==='' || $password==='') respond(['message'=>'Enter your username/email and password.'],422);
        $q=$p->prepare('SELECT id,name,surname,email,username,password_hash FROM users WHERE username=? OR email=? LIMIT 1');
        $q->execute([$login,strtolower($login)]);
        $user=$q->fetch();
        if (!$user || !password_verify($password,$user['password_hash'])) respond(['message'=>'Incorrect username/email or password.'],401);
        $session=auth_create_session((int)$user['id']);
        respond(['ok'=>true,'token'=>$session['token'],'expires_at'=>$session['expires_at'],'user'=>['id'=>(int)$user['id'],'name'=>$user['name'],'surname'=>$user['surname'],'email'=>$user['email'],'username'=>$user['username']]]);
    }

    if ($action === 'me') {
        $token=pg_request_token();
        $user=$token!==''?auth_session_user($token):null;
        if (!$user) respond(['message'=>'Please log in to ParcelGuard.'],401);
        respond(['ok'=>true,'user'=>$user]);
    }

    if ($action === 'logout') {
        $token=pg_request_token();
        if ($token!=='') $p->prepare('DELETE FROM auth_sessions WHERE token_hash=?')->execute([hash('sha256',$token)]);
        respond(['ok'=>true,'message'=>'Logged out.']);
    }

    respond(['message'=>'Unknown authentication action.'],404);
} catch (Throwable $e) {
    error_log('ParcelGuard auth: '.$e->getMessage());
    respond(['message'=>'Authentication request failed. Check MySQL and ParcelGuard_AUTH_ADDON.sql.'],500);
}
