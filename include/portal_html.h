#pragma once

// ============================================================
//  Paginas do portal - identidade visual Cesar School
//  Paleta oficial do site: laranja #ff6002, creme #fbfae6,
//  tinta #070606, cinza #5b5b5b. Fontes: DM Sans / Barlow.
//  Tudo inline: o portal funciona sem internet.
// ============================================================

static const char PORTAL_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cesar School &middot; Acesso &agrave; rede</title>
<style>
  :root{--laranja:#ff6002;--laranja2:#e25400;--creme:#fbfae6;--tinta:#070606;
        --cinza:#5b5b5b;--borda:#e6e6e6}
  *{box-sizing:border-box;margin:0;padding:0}
  body{min-height:100vh;display:flex;flex-direction:column;color:var(--tinta);overflow-x:hidden;
       font-family:"DM Sans","Barlow",system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;
       background:linear-gradient(180deg,#fff 0%,var(--creme) 100%)}
  .topo{display:flex;align-items:center;justify-content:space-between;gap:10px;
        padding:18px 22px;border-bottom:1px solid rgba(7,6,6,.06)}
  .tag{font-size:10px;letter-spacing:.6px;text-transform:uppercase;color:var(--cinza);
       background:#fff;border:1px solid var(--borda);border-radius:999px;padding:7px 12px;
       white-space:nowrap}
  .tag .ponto{display:inline-block;width:7px;height:7px;border-radius:50%;
              background:var(--laranja);margin-right:6px;vertical-align:0}
  main{flex:1;display:flex;align-items:center;justify-content:center;padding:26px 20px 30px}
  .card{width:100%;max-width:410px;background:#fff;border:1px solid var(--borda);
        border-radius:26px;padding:30px 26px 26px;text-align:center;
        box-shadow:0 20px 55px rgba(7,6,6,.08)}
  .logo{height:74px;width:auto;display:block;margin:0 auto 20px}
  h1{font-family:"Barlow","DM Sans",sans-serif;font-size:25px;line-height:1.15;
     letter-spacing:-.3px;font-weight:700}
  h1 em{font-style:normal;color:var(--laranja)}
  .sub{font-size:14px;line-height:1.55;color:var(--cinza);margin:10px auto 22px;max-width:320px}
  form{text-align:left}
  label{display:block;font-size:12px;font-weight:600;letter-spacing:.2px;margin:14px 0 6px}
  input{width:100%;padding:13px 14px;border:1px solid var(--borda);border-radius:12px;
        font-size:15px;font-family:inherit;color:var(--tinta);background:#fff;outline:none}
  input:focus{border-color:var(--laranja);box-shadow:0 0 0 3px rgba(255,96,2,.15)}
  .dica{font-size:11px;color:var(--cinza);margin-top:7px}
  button{width:100%;margin-top:22px;padding:14px;border:0;border-radius:26px;
         font-family:inherit;font-size:15px;font-weight:700;color:var(--tinta);
         background:var(--laranja);cursor:pointer;transition:background .2s,color .2s}
  button:hover{background:var(--laranja2);color:#fff}
  button:active{transform:translateY(1px)}
  .rodape{padding:0 20px 22px;text-align:center;font-size:11px;line-height:1.6;color:var(--cinza)}
  .rodape b{color:var(--tinta)}
  @media (max-width:380px){
    .topo{padding:14px 16px}
    .tag{font-size:9px;padding:6px 9px;letter-spacing:.4px}
    .card{padding:26px 20px 22px;border-radius:22px}
    .logo{height:64px}
    h1{font-size:22px}
  }
</style>
</head>
<body>
  <header class="topo">
    <span class="tag"><span class="ponto"></span>Rede institucional</span>
    <span class="tag">Wi-Fi seguro</span>
  </header>
  <main>
    <section class="card">
      <img class="logo" src="/logo.svg" alt="cesar school">
      <h1>Acesso &agrave; rede<br><em>Cesar School</em></h1>
      <p class="sub">Sua sess&atilde;o expirou. Entre com sua conta institucional
         para restabelecer a conex&atilde;o.</p>
      <form method="POST" action="/logar">
        <label for="email">E-mail institucional</label>
        <input id="email" name="email" type="email" inputmode="email"
               placeholder="nome@cesar.school" autocomplete="username"
               pattern="[^@\s]+@cesar\.school" title="Use seu e-mail @cesar.school" required>
        <label for="senha">Senha</label>
        <input id="senha" name="senha" type="password" placeholder="Sua senha"
               autocomplete="current-password" required>
        <p class="dica">Use a mesma senha do seu e-mail institucional.</p>
        <button type="submit">Entrar</button>
      </form>
    </section>
  </main>
  <footer class="rodape">
    <b>Cesar School</b> &middot; Recife, PE<br>
    Ambiente de laborat&oacute;rio &middot; demonstra&ccedil;&atilde;o acad&ecirc;mica
  </footer>
</body>
</html>)HTML";

static const char OK_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cesar School &middot; Acesso liberado</title>
<style>
  :root{--laranja:#ff6002;--laranja2:#e25400;--creme:#fbfae6;--tinta:#070606;
        --cinza:#5b5b5b;--borda:#e6e6e6}
  *{box-sizing:border-box;margin:0;padding:0}
  body{min-height:100vh;display:flex;flex-direction:column;color:var(--tinta);overflow-x:hidden;
       font-family:"DM Sans","Barlow",system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;
       background:linear-gradient(180deg,#fff 0%,var(--creme) 100%)}
  main{flex:1;display:flex;align-items:center;justify-content:center;padding:30px 20px}
  .card{width:100%;max-width:400px;background:#fff;border:1px solid var(--borda);
        border-radius:26px;padding:34px 26px 30px;text-align:center;
        box-shadow:0 20px 55px rgba(7,6,6,.08)}
  .logo{height:58px;width:auto;display:block;margin:0 auto 22px}
  .check{width:56px;height:56px;margin:0 auto 18px;border-radius:50%;display:grid;
         place-items:center;font-size:28px;font-weight:700;color:#fff;
         background:var(--laranja);box-shadow:0 8px 22px rgba(255,96,2,.35)}
  h1{font-family:"Barlow","DM Sans",sans-serif;font-size:24px;font-weight:700;
     letter-spacing:-.2px}
  p{font-size:14px;line-height:1.55;color:var(--cinza);margin:10px 0 24px}
  .botao{display:block;width:100%;padding:14px;border-radius:26px;text-decoration:none;
         font-size:15px;font-weight:700;color:var(--tinta);background:var(--laranja);
         transition:background .2s,color .2s}
  .botao:hover{background:var(--laranja2);color:#fff}
  .rodape{text-align:center;font-size:11px;color:var(--cinza);padding:0 20px 22px}
</style>
</head>
<body>
  <main>
    <section class="card">
      <img class="logo" src="/logo.svg" alt="cesar school">
      <div class="check">&#10003;</div>
      <h1>Acesso liberado</h1>
      <p>Sua conex&atilde;o foi restabelecida. Voc&ecirc; j&aacute; pode navegar normalmente.</p>
      <a class="botao" href="http://www.cesar.school">Continuar</a>
    </section>
  </main>
  <footer class="rodape">
    <b>Cesar School</b> &middot; Recife, PE &middot; Ambiente de laborat&oacute;rio
  </footer>
</body>
</html>)HTML";
