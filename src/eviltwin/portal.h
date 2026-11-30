#pragma once

// ============================================================
//  Paginas do portal cativo
//  Ficam em PROGMEM para nao ocupar RAM.
// ============================================================

static const char PORTAL_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Portal de Acesso</title>
<style>
  *{box-sizing:border-box;margin:0;padding:0}
  body{min-height:100vh;display:flex;align-items:center;justify-content:center;
       font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
       background:radial-gradient(circle at 20% 0%,#1e3a5f 0%,#0b1220 55%,#070b12 100%);
       color:#e6edf7;padding:20px}
  .card{width:100%;max-width:380px;background:rgba(17,25,40,.92);
        border:1px solid rgba(120,160,220,.18);border-radius:18px;
        padding:28px 24px;box-shadow:0 24px 60px rgba(0,0,0,.55)}
  .logo{width:46px;height:46px;border-radius:12px;display:grid;place-items:center;
        background:linear-gradient(135deg,#2f81f7,#1b4f9c);font-size:22px;
        margin-bottom:16px;box-shadow:0 6px 18px rgba(47,129,247,.35)}
  h1{font-size:20px;font-weight:650;letter-spacing:.2px}
  .sub{font-size:13px;line-height:1.5;color:#93a4bd;margin:8px 0 22px}
  label{display:block;font-size:12px;color:#9fb0c9;margin:14px 0 6px;
        text-transform:uppercase;letter-spacing:.6px}
  input{width:100%;padding:13px 14px;border-radius:10px;font-size:15px;
        background:#0c1422;border:1px solid #22314a;color:#e6edf7;outline:none}
  input:focus{border-color:#2f81f7;box-shadow:0 0 0 3px rgba(47,129,247,.18)}
  button{width:100%;margin-top:22px;padding:13px;border:0;border-radius:10px;
         font-size:15px;font-weight:600;color:#fff;cursor:pointer;
         background:linear-gradient(135deg,#2f81f7,#1b5fd0)}
  button:active{transform:translateY(1px)}
  .foot{margin-top:20px;font-size:11px;color:#5f7189;text-align:center}
</style>
</head>
<body>
  <div class="card">
    <div class="logo">&#9672;</div>
    <h1>Laborat&oacute;rio IoT</h1>
    <p class="sub">Sua sess&atilde;o expirou. Confirme os dados da rede
       para restabelecer a conex&atilde;o.</p>
    <form method="POST" action="/logar">
      <label for="email">E-mail</label>
      <input id="email" name="email" type="email" placeholder="voce@empresa.com"
             autocomplete="username" required>
      <label for="senha">Senha do Wi-Fi</label>
      <input id="senha" name="senha" type="password" placeholder="********"
             autocomplete="current-password" required>
      <button type="submit">Conectar</button>
    </form>
    <p class="foot">Ambiente de laborat&oacute;rio &middot; demonstra&ccedil;&atilde;o acad&ecirc;mica</p>
  </div>
</body>
</html>)HTML";

static const char OK_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Conectado</title>
<style>
  *{box-sizing:border-box;margin:0;padding:0}
  body{min-height:100vh;display:flex;align-items:center;justify-content:center;
       font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
       background:radial-gradient(circle at 20% 0%,#14351f 0%,#0b1220 55%,#070b12 100%);
       color:#e6edf7;padding:20px}
  .card{width:100%;max-width:360px;text-align:center;background:rgba(17,25,40,.92);
        border:1px solid rgba(80,200,140,.22);border-radius:18px;padding:34px 24px;
        box-shadow:0 24px 60px rgba(0,0,0,.55)}
  .check{width:58px;height:58px;margin:0 auto 18px;border-radius:50%;
         display:grid;place-items:center;font-size:30px;color:#0b1220;
         background:linear-gradient(135deg,#3ddc84,#1fa45c)}
  h1{font-size:20px;font-weight:650}
  p{font-size:14px;color:#93a4bd;margin-top:10px;line-height:1.5}
</style>
</head>
<body>
  <div class="card">
    <div class="check">&#10003;</div>
    <h1>Conectado com sucesso</h1>
    <p>Voc&ecirc; j&aacute; pode fechar esta p&aacute;gina e continuar navegando.</p>
  </div>
</body>
</html>)HTML";
