#include "web.h"
#include "config.h"
#include "storage.h"
#include "reader.h"
#include "ui.h"
#include "settings.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

static WebServer server(AppConfig::WEB_PORT);
static File uploadFile;
static String uploadPath;
static String uploadTempPath;
static size_t uploadBytes = 0;
static bool uploadFailed = false;
static bool uploadRequestFailed = false;
static bool uploadRequestActive = false;
static uint16_t uploadRequestSuccessCount = 0;
static String uploadFailureReason;
static String pendingBookPath;
static bool wifiEnabled = false;
static bool wifiShutdownPending = false;
static uint32_t wifiShutdownAt = 0;

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#081321"><title>M5 TXT Reader</title>
<style>
:root{color-scheme:dark;--bg:#081321;--panel:#111f32;--panel2:#172941;--line:#29415d;--text:#f2f6ff;--muted:#91a5bd;--mint:#68e0c2;--blue:#77a9ff;--amber:#ffc978;--red:#ff8795}
*{box-sizing:border-box}body{margin:0;min-height:100vh;background:radial-gradient(950px 520px at 90% -12%,#24436a 0%,transparent 58%),var(--bg);color:var(--text);font:15px/1.5 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
button,input,select{font:inherit}button{cursor:pointer}.wrap{max-width:980px;margin:auto;padding:20px 16px 46px}
.top{display:flex;align-items:center;justify-content:space-between;gap:14px;margin:5px 0 22px}.brand{display:flex;align-items:center;gap:12px}.logo{width:46px;height:46px;border-radius:15px;background:linear-gradient(145deg,var(--mint),var(--blue));display:grid;place-items:center;color:#071321;font-weight:950;font-size:19px;box-shadow:0 10px 32px #4bdcbb22}.brand h1{font-size:20px;line-height:1.15;margin:0}.sub{color:var(--muted);font-size:12px;margin-top:5px}.status{border:1px solid var(--line);border-radius:999px;padding:8px 12px;color:var(--mint);font-size:12px;white-space:nowrap;background:#102338}
.hero{border:1px solid #33516e;border-radius:22px;padding:20px;background:linear-gradient(115deg,#18364a,#14243a 60%,#192e48);box-shadow:0 18px 45px #0002}.hero h2{font-size:21px;margin:0 0 5px}.hero p{margin:0;color:#a8bdd1;font-size:13px}.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:17px}.stat{border:1px solid #39536d;background:#0d1d30a8;border-radius:14px;padding:11px 13px}.stat strong{display:block;font-size:21px;color:var(--mint)}.stat span{font-size:11px;color:var(--muted)}
.card{background:linear-gradient(160deg,#14253a,#101c2d);border:1px solid var(--line);border-radius:20px;padding:18px;margin:14px 0;box-shadow:0 14px 35px #0002}.card-head{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:12px}.card h2{font-size:17px;margin:0}.muted{color:var(--muted);font-size:12px}
.row{display:flex;align-items:center;gap:9px;flex-wrap:wrap}.label{color:var(--muted);font-size:12px}.select,.search{background:#0b1727;color:var(--text);border:1px solid #36506e;border-radius:11px;padding:10px 12px;outline:none}.search{width:100%;min-width:170px}.select:focus,.search:focus{border-color:var(--mint);box-shadow:0 0 0 3px #68e0c21a}
.drop{border:1.5px dashed #46617f;border-radius:16px;padding:22px 14px;text-align:center;background:#0b1727;margin-top:14px;transition:.18s}.drop.active{border-color:var(--mint);background:#102b34}.drop strong{display:block;font-size:15px}.drop p{margin:5px 0 13px;color:var(--muted);font-size:12px}
.btn{border:0;border-radius:11px;background:linear-gradient(120deg,#65dec0,#79aaff);padding:10px 14px;color:#071321;font-weight:750;font-size:13px;transition:transform .15s,filter .15s}.btn:hover{filter:brightness(1.08);transform:translateY(-1px)}.btn:disabled{opacity:.5;cursor:default;transform:none}.btn.secondary{background:#203550;color:var(--text);border:1px solid #36506e}.btn.danger{background:#3a2330;color:#ffabb4;border:1px solid #70404b}.btn.icon{padding:8px 10px;min-width:38px}.bar{height:7px;background:#23364e;border-radius:99px;overflow:hidden;margin-top:12px}.bar>i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--mint),var(--blue));transition:width .18s}.hint{font-size:12px;color:var(--muted);margin-top:10px}
.reader{display:grid;grid-template-columns:minmax(0,1fr) auto;align-items:center;gap:12px}.reader-title{font-weight:700;overflow-wrap:anywhere}.reader-meta{font-size:12px;color:var(--muted);margin-top:3px}.reader-controls{display:flex;align-items:center;gap:6px;flex-wrap:wrap}.reader-controls input{width:70px}
.setting-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}
.setting{display:flex;flex-direction:column;gap:7px;min-width:0}
.setting input[type=range]{width:100%;accent-color:var(--mint)}
.setting .select{width:100%}
@media(max-width:680px){.setting-grid{grid-template-columns:1fr}}
.tabbar{display:flex;gap:8px;flex-wrap:wrap;margin:15px 0}.tab{border:1px solid #36506e;background:#14253a;color:var(--muted);padding:11px 15px;border-radius:12px;font-weight:750}.tab.active{background:linear-gradient(120deg,#65dec0,#79aaff);color:#071321;border-color:transparent}.tab-panel[hidden]{display:none!important}.network-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}.network-item{background:#0b1727;border:1px solid #29415d;border-radius:12px;padding:12px;min-width:0}.network-item strong{display:block;overflow-wrap:anywhere;margin-top:5px}.toolbar{display:grid;grid-template-columns:minmax(180px,1fr) 150px 150px auto;gap:9px;margin:12px 0 14px}.book-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.book{min-width:0;border:1px solid #2b4561;border-radius:15px;padding:13px;background:linear-gradient(150deg,#142940,#102036);display:flex;flex-direction:column;gap:10px}.book-top{display:flex;align-items:flex-start;gap:10px}.cover{width:39px;height:46px;flex:none;border-radius:10px;background:linear-gradient(145deg,#274d6a,#23324d);display:grid;place-items:center;color:var(--mint);font-weight:800;font-size:12px}.info{min-width:0;flex:1}.title{font-weight:700;line-height:1.3;overflow-wrap:anywhere}.meta{font-size:11px;color:var(--muted);margin-top:5px;display:flex;flex-wrap:wrap;gap:6px;align-items:center}.badge{display:inline-flex;align-items:center;padding:3px 7px;border-radius:99px;font-size:10px;border:1px solid #35516d;color:#aac0d7;background:#1a3048}.badge.sd{color:#9bc0ff;border-color:#3a5b88;background:#172b49}.badge.flash{color:#8cebd6;border-color:#326d64;background:#14332f}.actions{display:flex;gap:6px;flex-wrap:wrap}.actions .btn{padding:8px 10px;font-size:11px;flex:1}.favorite{color:var(--amber);background:#382f21;border:1px solid #675333}.empty{text-align:center;padding:30px 10px;color:var(--muted);border:1px dashed #344c65;border-radius:15px;grid-column:1/-1}
.footer{margin-top:20px;color:#71859f;font-size:11px;text-align:center}.toast{position:fixed;left:50%;bottom:18px;transform:translate(-50%,20px);opacity:0;transition:.22s;background:#203550;border:1px solid #426080;border-radius:12px;padding:11px 15px;max-width:90vw;box-shadow:0 10px 30px #0005;font-size:13px;z-index:5}.toast.show{opacity:1;transform:translate(-50%,0)}input[type=file]{display:none}
dialog{width:min(760px,calc(100% - 24px));max-height:85vh;border:1px solid #3b5875;border-radius:18px;padding:0;background:#0d1c2e;color:var(--text);box-shadow:0 25px 90px #0009}dialog::backdrop{background:#020811c9;backdrop-filter:blur(4px)}.modal-head{position:sticky;top:0;background:#14253a;padding:14px 17px;display:flex;align-items:center;justify-content:space-between;gap:10px;border-bottom:1px solid var(--line)}.modal-head strong{overflow-wrap:anywhere}.preview-text{white-space:pre-wrap;overflow-wrap:anywhere;margin:0;padding:18px;max-height:65vh;overflow:auto;font:14px/1.7 ui-monospace,SFMono-Regular,Consolas,monospace;color:#e4edf7}.modal-actions{display:flex;gap:7px}
@media(max-width:680px){.wrap{padding:15px 12px 35px}.top{align-items:flex-start}.brand h1{font-size:18px}.status{font-size:10px;padding:7px 9px}.hero{padding:17px}.hero h2{font-size:19px}.toolbar{grid-template-columns:1fr 1fr}.toolbar .search{grid-column:1/-1}.book-grid{grid-template-columns:1fr}.reader{grid-template-columns:1fr}.reader-controls{justify-content:flex-start}.card{padding:15px}.stats{gap:7px}.stat{padding:9px}.stat strong{font-size:19px}}

/* 1.7.1 real tabs, resilient clipboard, and network state handling */
:focus-visible{outline:2px solid var(--mint);outline-offset:3px}
::selection{background:#68e0c255;color:#fff}
.card{transition:border-color .18s,transform .18s,box-shadow .18s}
.card:hover{border-color:#3b5d7d;box-shadow:0 18px 42px #0003}
.book{transition:transform .16s,border-color .16s,background .16s}
.book:hover{transform:translateY(-2px);border-color:#52769a}
.btn:active{transform:translateY(1px) scale(.98)}
.drop{position:relative;overflow:hidden}
.drop:before{content:'⇧';display:grid;place-items:center;width:34px;height:34px;margin:0 auto 8px;border-radius:11px;background:#1a354c;color:var(--mint);font-size:21px;font-weight:800}
.status{box-shadow:inset 0 1px #ffffff0a}
.stat{transition:background .18s,border-color .18s}
.stat:hover{background:#132a40;border-color:#52718e}
.setting input[type=range]{cursor:pointer}
@media(max-width:680px){.setting-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.network-grid{grid-template-columns:1fr}.tabbar{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px}.tab{padding:10px 6px;font-size:12px}}
@media(max-width:420px){.setting-grid{grid-template-columns:1fr}.stats{grid-template-columns:repeat(3,minmax(0,1fr))}.stat span{font-size:9px}.reader-controls .btn{flex:1}.reader-controls input{flex:1;min-width:55px}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{scroll-behavior:auto!important;transition:none!important;animation:none!important}}
</style>
</head>
<body>
<main class="wrap">
<header class="top">
 <div class="brand"><div class="logo">TXT</div><div><h1>M5 TXT Reader</h1><div class="sub">Управление библиотекой StickS3</div></div></div>
 <div class="status" id="status">● Подключение…</div>
</header>
<section class="hero">
 <h2>Ваша библиотека — под рукой</h2>
 <p>Загружайте книги по Wi-Fi, управляйте файлами и переключайте страницы прямо с телефона.</p>
 <div class="stats">
  <div class="stat"><strong id="totalCount">—</strong><span>КНИГ В БИБЛИОТЕКЕ</span></div>
  <div class="stat"><strong id="flashCount">—</strong><span>ВО ВНУТРЕННЕЙ ПАМЯТИ</span></div>
  <div class="stat"><strong id="sdCount">—</strong><span>НА microSD</span></div>
 </div>
</section>


<nav class="tabbar" role="tablist" aria-label="Разделы">
 <button class="tab active" id="tabButton-library" role="tab" aria-selected="true" aria-controls="tab-library" data-tab="library">📚 Библиотека</button>
 <button class="tab" id="tabButton-settings" role="tab" aria-selected="false" aria-controls="tab-settings" data-tab="settings">⚙ Настройки</button>
 <button class="tab" id="tabButton-network" role="tab" aria-selected="false" aria-controls="tab-network" data-tab="network">📶 Wi-Fi и сеть</button>
</nav>
<section class="tab-panel" id="tab-library" role="tabpanel" data-panel="library">
<section class="card">
 <div class="card-head"><div><h2>Добавить книги</h2><div class="muted">TXT · UTF-8 · до 1 МБ на файл</div></div><div class="row"><span class="badge" id="storage">Flash</span><span class="badge" id="flashSpace">Свободно: —</span></div></div>
 <div class="row"><label class="label" for="target">Место сохранения</label><select class="select" id="target"><option value="flash">Внутренняя память</option><option value="sd" disabled>microSD</option></select></div>
 <div class="drop" id="drop"><strong>Перетащите сюда TXT-файлы</strong><p>или выберите один или несколько файлов на телефоне</p><label class="btn" for="files">Выбрать файлы</label><input id="files" type="file" accept=".txt,text/plain" multiple></div>
 <div class="bar"><i id="progressFill"></i></div><div class="hint" id="uploadText">Можно загрузить несколько книг за один раз. Существующий файл заменяется только после успешной загрузки.</div>
</section>

<section class="card">
 <div class="card-head"><div><h2>Чтение на устройстве</h2><div class="muted">Удалённое управление текущей книгой</div></div><span class="badge" id="readerState">Не открыта</span></div>
 <div class="reader">
  <div><div class="reader-title" id="readerTitle">Откройте книгу из библиотеки</div><div class="reader-meta" id="readerMeta">Прогресс чтения появится здесь</div></div>
  <div class="reader-controls">
   <button class="btn secondary" data-reader="prev" title="Предыдущая страница">←</button>
   <button class="btn secondary" data-reader="next" title="Следующая страница">→</button>
   <input class="select" id="gotoPage" type="number" min="1" value="1" aria-label="Номер страницы">
   <button class="btn secondary" id="gotoBtn">Перейти</button>
   <button class="btn danger" data-reader="home">В библиотеку</button>
  </div>
 </div>
 <div class="bar"><i id="readerProgress"></i></div>
</section>

<section class="card">
 <div class="card-head"><div><h2>Библиотека</h2><div class="muted" id="count">Загрузка списка…</div></div><button class="btn secondary" id="refresh">Обновить</button></div>
 <div class="toolbar">
  <input class="search" id="search" type="search" placeholder="Поиск по названию книги…">
  <select class="select" id="source"><option value="all">Все накопители</option><option value="flash">Внутренняя память</option><option value="sd">microSD</option><option value="favorite">Избранное ★</option></select>
  <select class="select" id="sort"><option value="name">По названию</option><option value="size-desc">Сначала большие</option><option value="size-asc">Сначала маленькие</option></select>
  <button class="btn secondary" id="clearSearch">Сбросить</button>
 </div>
 <div id="books" class="book-grid"></div>
</section>

</section>
<section class="tab-panel" id="tab-settings" role="tabpanel" data-panel="settings" hidden>
<section class="card">
 <div class="card-head"><div><h2>Настройки экрана</h2><div class="muted">Сохраняются в памяти устройства</div></div><span class="badge">Устройство</span></div>
 <div class="setting-grid">
  <label class="setting"><span class="label">Яркость <b id="brightnessValue">160</b></span><input id="brightness" type="range" min="30" max="255" value="160"></label>
  <label class="setting"><span class="label">Размер текста</span><select class="select" id="fontScale"><option value="1">Обычный</option><option value="1.1">Крупнее</option><option value="1.2">Большой</option><option value="1.3">Очень большой</option></select></label>
  <label class="setting"><span class="label">Стиль страницы</span><select class="select" id="paperTheme"><option value="0">Тёплая бумага</option><option value="1">Тёмная страница</option></select></label>
 </div>
 <div class="hint" id="settingsHint">Изменения применяются сразу и сохраняются после перезапуска.</div>
</section>


</section>
<section class="tab-panel" id="tab-network" role="tabpanel" data-panel="network" hidden>
<section class="card" id="networkTab">
 <div class="card-head"><div><h2>Wi-Fi и сеть</h2><div class="muted">Параметры подключения к локальной сети устройства</div></div><span class="badge" id="wifiState">Проверка…</span></div>
 <div class="network-grid">
  <div class="network-item"><span class="label">Имя сети (SSID)</span><strong id="wifiSsid">—</strong></div>
  <div class="network-item"><span class="label">Пароль Wi-Fi</span><strong id="wifiPassword">—</strong><button class="btn secondary" id="copyWifiPassword" style="margin-top:9px">Копировать пароль</button></div>
  <div class="network-item"><span class="label">Адрес панели</span><strong id="wifiAddress">192.168.4.1</strong></div>
 </div>
 <div class="row" style="margin-top:15px"><button class="btn danger" id="wifiOff">Отключить Wi-Fi на устройстве</button></div>
 <div class="hint">После отключения веб-панель станет недоступна. Для повторного включения удерживайте кнопку B на M5StickS3 около 1 секунды, находясь в библиотеке. Книги и чтение продолжат работать без Wi-Fi и без microSD.</div>
</section>

</section>
<div class="footer">M5StickS3 TXT Reader v1.8.1 · Локальная сеть устройства · Никакие файлы не отправляются в интернет</div>
</main>
<dialog id="preview">
 <div class="modal-head"><strong id="previewTitle">Предпросмотр книги</strong><div class="modal-actions"><a class="btn secondary" id="previewDownload" href="#">Скачать</a><button class="btn danger" id="closePreview">Закрыть</button></div></div>
 <pre class="preview-text" id="previewText">Загрузка…</pre>
</dialog>
<div class="toast" id="toast" role="status" aria-live="polite"></div>

<script>
const $=s=>document.querySelector(s);
function loadFavorites(){try{const value=JSON.parse(localStorage.getItem('m5txt-favorites')||'[]');return Array.isArray(value)?value:[]}catch(error){return []}}
const state={books:[],favorites:new Set(loadFavorites()),reader:null};
let toastTimer;let readerBusy=false;let uploadBusy=false;
function selectTab(name,scroll=true){
 const allowed=['library','settings','network'];if(!allowed.includes(name))name='library';
 document.querySelectorAll('[data-panel]').forEach(panel=>{panel.hidden=panel.dataset.panel!==name});
 document.querySelectorAll('[data-tab]').forEach(button=>{const active=button.dataset.tab===name;button.classList.toggle('active',active);button.setAttribute('aria-selected',active?'true':'false')});
 try{sessionStorage.setItem('m5txt-tab',name)}catch(error){}
 if(scroll)window.scrollTo({top:0,behavior:'smooth'});
}
document.querySelectorAll('[data-tab]').forEach(button=>button.addEventListener('click',()=>selectTab(button.dataset.tab)));
function toast(message){const el=$('#toast');el.textContent=message;el.classList.add('show');clearTimeout(toastTimer);toastTimer=setTimeout(()=>el.classList.remove('show'),2800)}
function esc(value){return String(value).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}
function fmt(n){if(n<1024)return n+' Б';if(n<1048576)return (n/1024).toFixed(1)+' КБ';return (n/1048576).toFixed(2)+' МБ'}
function saveFavorites(){try{localStorage.setItem('m5txt-favorites',JSON.stringify([...state.favorites]))}catch(error){toast('Избранное недоступно в хранилище браузера')}}
function isSd(book){return String(book.path).startsWith('/sd/')}
async function refresh(){
 try{
  const response=await fetch('/api/books',{cache:'no-store'});if(!response.ok)throw Error('HTTP '+response.status);
  const data=await response.json();state.books=Array.isArray(data.books)?data.books:[];
  $('#count').textContent=state.books.length+' книг · Flash и microSD';
  $('#totalCount').textContent=state.books.length;
  $('#flashCount').textContent=state.books.filter(b=>!isSd(b)).length;
  $('#sdCount').textContent=state.books.filter(isSd).length;
  $('#storage').textContent=data.storage||'Flash';
  renderBooks();
 }catch(error){$('#count').textContent='Нет связи с устройством';toast('Не удалось обновить библиотеку')}
}
function renderBooks(){
 const query=$('#search').value.trim().toLocaleLowerCase();
 const source=$('#source').value;
 let list=state.books.filter(book=>{
  const favorite=state.favorites.has(book.path);
  const sourceOk=source==='all'||(source==='sd'&&isSd(book))||(source==='flash'&&!isSd(book))||(source==='favorite'&&favorite);
  return sourceOk&&(!query||String(book.title).toLocaleLowerCase().includes(query)||String(book.path).toLocaleLowerCase().includes(query));
 });
 const sort=$('#sort').value;
 list.sort((a,b)=>sort==='size-desc'?b.size-a.size:sort==='size-asc'?a.size-b.size:String(a.title).localeCompare(String(b.title),'ru'));
 const root=$('#books');root.innerHTML='';
 if(!list.length){const empty=document.createElement('div');empty.className='empty';empty.textContent=state.books.length?'Ничего не найдено. Измените поиск или фильтр.':'Пока нет книг. Загрузите первый TXT-файл выше.';root.appendChild(empty);return}
 for(const book of list){
  const card=document.createElement('article');card.className='book';
  const sd=isSd(book);
  const top=document.createElement('div');top.className='book-top';
  const cover=document.createElement('div');cover.className='cover';cover.textContent='TXT';
  const info=document.createElement('div');info.className='info';
  const title=document.createElement('div');title.className='title';title.textContent=book.title;
  const meta=document.createElement('div');meta.className='meta';
  const badge=document.createElement('span');badge.className='badge '+(sd?'sd':'flash');badge.textContent=sd?'microSD':'Flash';
  const size=document.createElement('span');size.textContent=fmt(book.size);
  meta.append(badge,size);info.append(title,meta);top.append(cover,info);
  const actions=document.createElement('div');actions.className='actions';
  const open=document.createElement('button');open.className='btn';open.textContent='Открыть';open.onclick=()=>openBook(book.path);
  const preview=document.createElement('button');preview.className='btn secondary';preview.textContent='Просмотр';preview.onclick=()=>showPreview(book);
  const download=document.createElement('a');download.className='btn secondary';download.textContent='Скачать';download.href='/api/download?path='+encodeURIComponent(book.path);
  const favorite=document.createElement('button');favorite.className='btn icon '+(state.favorites.has(book.path)?'favorite':'secondary');favorite.textContent=state.favorites.has(book.path)?'★':'☆';favorite.title='Добавить в избранное';favorite.onclick=()=>{if(state.favorites.has(book.path))state.favorites.delete(book.path);else state.favorites.add(book.path);saveFavorites();renderBooks()};
  const remove=document.createElement('button');remove.className='btn icon danger';remove.textContent='×';remove.title='Удалить книгу';remove.onclick=()=>deleteBook(book.path,book.title);
  actions.append(open,preview,download,favorite,remove);card.append(top,actions);root.appendChild(card);
 }
}
async function openBook(path){
 try{const response=await fetch('/api/open?path='+encodeURIComponent(path),{method:'POST'});const data=await response.json();if(!response.ok||!data.ok)throw Error(data.error||'Open failed');toast('Книга отправлена на устройство');setTimeout(updateReader,350)}catch(error){toast('Не удалось открыть книгу')}
}
async function deleteBook(path,title){
 if(!confirm('Удалить «'+title+'» с устройства?'))return;
 try{const response=await fetch('/api/delete?path='+encodeURIComponent(path),{method:'POST'});const data=await response.json();if(!data.ok)throw Error(data.error||'Delete failed');state.favorites.delete(path);saveFavorites();toast('Книга удалена');refresh();updateReader()}catch(error){toast('Не удалось удалить книгу')}
}
async function showPreview(book){
 const dialog=$('#preview');$('#previewTitle').textContent=book.title;$('#previewText').textContent='Загрузка текста…';$('#previewDownload').href='/api/download?path='+encodeURIComponent(book.path);
 dialog.showModal();
 try{const response=await fetch('/api/preview?path='+encodeURIComponent(book.path));if(!response.ok)throw Error();$('#previewText').textContent=await response.text()}catch(error){$('#previewText').textContent='Не удалось загрузить предпросмотр.'}
}
function upload(files){
 const selected=Array.from(files||[]);
 const accepted=selected.filter(file=>/\.txt$/i.test(file.name)&&file.size<=1048576);
 const rejected=selected.length-accepted.length;
 if(!accepted.length){toast('Выберите TXT-файлы размером до 1 МБ');if(rejected)$('#uploadText').textContent='Пропущено файлов: '+rejected+'. Поддерживаются только TXT до 1 МБ.';return}
 if(uploadBusy){toast('Дождитесь завершения текущей загрузки');return}
 const targetSelect=$('#target');
 if(!targetSelect.value||targetSelect.options[targetSelect.selectedIndex].disabled){toast('Нет доступного места для сохранения');return}
 const target=targetSelect.value;
 const totalBytes=Math.max(1,accepted.reduce((sum,file)=>sum+file.size,0));
 let completedBytes=0,uploaded=0;
 const failures=[];
 uploadBusy=true;
 $('#files').disabled=true;
 $('#drop').style.pointerEvents='none';
 $('#progressFill').style.width='0%';
 $('#uploadText').textContent='Подготовлено файлов: '+accepted.length+'. Загрузка по одному файлу…';

 function finish(){
  uploadBusy=false;
  $('#files').disabled=false;
  $('#drop').style.pointerEvents='';
  $('#files').value='';
  $('#progressFill').style.width='0%';
  if(uploaded)toast('Загружено файлов: '+uploaded);
  if(failures.length){
   const first=failures[0];
   $('#uploadText').textContent='Успешно: '+uploaded+' из '+accepted.length+'. Ошибка: '+first;
   toast('Не удалось загрузить '+failures.length+' файл(ов): '+first);
  }else{
   $('#uploadText').textContent='Готово: '+uploaded+' из '+accepted.length+' файлов сохранено.';
  }
  if(rejected)toast('Пропущено файлов: '+rejected+' (нужны TXT до 1 МБ)');
  refresh();updateStatus();
 }

 function sendNext(index){
  if(index>=accepted.length){finish();return}
  const file=accepted[index];
  const form=new FormData();
  form.append('file',file,file.name);
  const xhr=new XMLHttpRequest();
  let settled=false;
  const settle=(ok,message)=>{
   if(settled)return;
   settled=true;
   if(ok)uploaded++;
   else failures.push(file.name+': '+message);
   completedBytes+=file.size;
   sendNext(index+1);
  };
  xhr.open('POST','/api/upload?target='+encodeURIComponent(target));
  xhr.timeout=180000;
  xhr.upload.onprogress=event=>{
   if(event.lengthComputable){
    const current=Math.min(file.size,event.loaded);
    const percent=Math.round(((completedBytes+current)/totalBytes)*100);
    $('#progressFill').style.width=Math.max(0,Math.min(100,percent))+'%';
    $('#uploadText').textContent='Файл '+(index+1)+' из '+accepted.length+': '+file.name+' · '+percent+'%';
   }
  };
  xhr.onload=()=>{
   let data={};
   try{data=JSON.parse(xhr.responseText)}catch(error){}
   const ok=xhr.status>=200&&xhr.status<300&&data.ok&&Number(data.uploaded)>0;
   settle(Boolean(ok),data.error||('HTTP '+xhr.status));
  };
  xhr.onerror=()=>settle(false,'соединение прервано');
  xhr.ontimeout=()=>settle(false,'истекло время ожидания');
  xhr.onabort=()=>settle(false,'передача отменена');
  $('#uploadText').textContent='Файл '+(index+1)+' из '+accepted.length+': '+file.name+' · подготовка…';
  xhr.send(form);
 }
 sendNext(0);
}
async function updateReader(){
 try{
  const response=await fetch('/api/reader',{cache:'no-store'});if(!response.ok)throw Error('HTTP '+response.status);const data=await response.json();state.reader=data;
  if(!data.open){$('#readerState').textContent='Не открыта';$('#readerTitle').textContent='Откройте книгу из библиотеки';$('#readerMeta').textContent='Прогресс чтения появится здесь';$('#readerProgress').style.width='0%';return}
  $('#readerState').textContent='Чтение';$('#readerTitle').textContent=data.title;
  $('#readerMeta').textContent='Страница '+data.page+' из '+data.pages+' · '+data.progress+'%';
  $('#readerProgress').style.width=Math.max(0,Math.min(100,Number(data.progress)||0))+'%';
  $('#gotoPage').max=data.pages;$('#gotoPage').min=1;$('#gotoPage').value=data.page;
  document.querySelector('[data-reader="prev"]').disabled=Number(data.page)<=1;
  document.querySelector('[data-reader="next"]').disabled=Number(data.page)>=Number(data.pages);
  $('#gotoBtn').disabled=Number(data.pages)<1;
 }catch(error){$('#readerState').textContent='Нет связи'}
}
async function readerAction(action,extra){
 if(readerBusy)return;readerBusy=true;
 const controls=[...document.querySelectorAll('[data-reader]'),$('#gotoBtn')];controls.forEach(button=>button.disabled=true);
 try{const response=await fetch('/api/reader/'+action+(extra||''),{method:'POST',cache:'no-store'});const data=await response.json();if(!response.ok||!data.ok)throw Error(data.error||'Reader action failed');await updateReader()}
 catch(error){toast(error.message||'Не удалось управлять чтением')}
 finally{readerBusy=false;await updateReader()}}
$('#files').addEventListener('change',event=>upload(event.target.files));
$('#refresh').onclick=()=>{refresh();updateReader()};
$('#search').addEventListener('input',renderBooks);$('#source').addEventListener('change',renderBooks);$('#sort').addEventListener('change',renderBooks);
$('#clearSearch').onclick=()=>{$('#search').value='';$('#source').value='all';$('#sort').value='name';renderBooks()};
$('#target').addEventListener('change',()=>{$('#uploadText').textContent='Выбрано хранилище: '+($('#target').value==='sd'?'microSD':'внутренняя память')+'.'});
$('#drop').addEventListener('dragover',event=>{event.preventDefault();$('#drop').classList.add('active')});
$('#drop').addEventListener('dragleave',()=>$('#drop').classList.remove('active'));
$('#drop').addEventListener('drop',event=>{event.preventDefault();$('#drop').classList.remove('active');upload(event.dataTransfer.files)});
document.querySelectorAll('[data-reader]').forEach(button=>button.addEventListener('click',()=>readerAction(button.dataset.reader)));
$('#gotoBtn').onclick=()=>{const page=Math.max(1,Number($('#gotoPage').value)||1);readerAction('goto','?page='+page)};
$('#closePreview').onclick=()=>$('#preview').close();
// Keyboard navigation: arrows change pages while the reader is open; / focuses search.
document.addEventListener('keydown',event=>{
 if(event.key==='Escape'&&$('#preview').open){$('#preview').close();return;}
 const tag=(document.activeElement&&document.activeElement.tagName||'').toLowerCase();
 if(tag==='input'||tag==='select'||tag==='textarea'||$('#preview').open)return;
 if(event.key==='/'&&!event.ctrlKey&&!event.metaKey){event.preventDefault();$('#search').focus();return;}
 if(!state.reader||!state.reader.open)return;
 if(event.key==='ArrowRight'||event.key==='PageDown'){event.preventDefault();readerAction('next');}
 else if(event.key==='ArrowLeft'||event.key==='PageUp'){event.preventDefault();readerAction('prev');}
 else if(event.key==='Home'){event.preventDefault();readerAction('goto','?page=1');}
 else if(event.key==='End'){event.preventDefault();readerAction('goto','?page='+state.reader.pages);}
});
async function loadSettings(){
 try{
  const response=await fetch('/api/settings',{cache:'no-store'});if(!response.ok)throw Error();
  const data=await response.json();
  $('#brightness').value=data.brightness;$('#brightnessValue').textContent=data.brightness;
  $('#fontScale').value=String(data.textScale);$('#paperTheme').value=data.darkPaper?'1':'0';
 }catch(error){$('#settingsHint').textContent='Не удалось загрузить настройки экрана.'}
}
async function saveSettings(){
 const params=new URLSearchParams({brightness:$('#brightness').value,scale:$('#fontScale').value,dark:$('#paperTheme').value});
 try{
  const response=await fetch('/api/settings?'+params.toString(),{method:'POST'});
  const data=await response.json();if(!response.ok||!data.ok)throw Error(data.error||'Ошибка');
  $('#brightnessValue').textContent=$('#brightness').value;
  $('#settingsHint').textContent='Настройки сохранены.';
  toast('Настройки экрана применены');
 }catch(error){$('#settingsHint').textContent='Не удалось сохранить настройки.';toast('Ошибка сохранения настроек')}
}
$('#brightness').addEventListener('input',()=>$('#brightnessValue').textContent=$('#brightness').value);
$('#brightness').addEventListener('change',saveSettings);
$('#fontScale').addEventListener('change',saveSettings);
$('#paperTheme').addEventListener('change',saveSettings);

async function loadNetwork(){try{const response=await fetch('/api/network',{cache:'no-store'});if(!response.ok)throw Error();const data=await response.json();$('#wifiSsid').textContent=data.ssid;$('#wifiPassword').textContent=data.password;$('#wifiAddress').textContent=data.ip;$('#wifiState').textContent=data.enabled?'Включена':'Выключена';$('#wifiOff').disabled=!data.enabled}catch(error){$('#wifiState').textContent='Нет связи'}}
$('#copyWifiPassword').onclick=async()=>{
 const password=$('#wifiPassword').textContent;
 try{if(navigator.clipboard&&window.isSecureContext){await navigator.clipboard.writeText(password)}else{
  const area=document.createElement('textarea');area.value=password;area.style.position='fixed';area.style.opacity='0';document.body.appendChild(area);area.select();
  const copied=document.execCommand('copy');area.remove();if(!copied)throw Error('copy failed');
 }toast('Пароль скопирован')}catch(error){toast('Не удалось скопировать. Выделите пароль и скопируйте вручную')}
};
$('#wifiOff').onclick=async()=>{if(!confirm('Отключить Wi-Fi на M5StickS3? Для повторного включения удерживайте кнопку B на устройстве.'))return;try{const response=await fetch('/api/wifi/off',{method:'POST'});const data=await response.json();if(!response.ok||!data.ok)throw Error();toast('Wi-Fi отключается…')}catch(error){toast('Не удалось отключить Wi-Fi')}};
async function updateStatus(){
 try{
  const response=await fetch('/api/status',{cache:'no-store'});if(!response.ok)throw Error('HTTP '+response.status);
  const data=await response.json();
  $('#status').textContent='● '+data.clients+' подключ.';
  $('#storage').textContent=data.storage||'Flash';
  const flashOption=$('#target').querySelector('option[value=flash]');
  const sdOption=$('#target').querySelector('option[value=sd]');
  flashOption.disabled=!data.flash;
  sdOption.disabled=!data.sd;
  if(data.flash&&data.sd){if($('#target').options[$('#target').selectedIndex].disabled)$('#target').value='flash'}
  else if(data.flash)$('#target').value='flash';
  else if(data.sd)$('#target').value='sd';
  else $('#uploadText').textContent='Нет доступной памяти для загрузки книг.';
  $('#files').disabled=uploadBusy||(!data.flash&&!data.sd);
  const total=Number(data.flashTotal)||0,used=Number(data.flashUsed)||0;
  $('#flashSpace').textContent=total>0?'Свободно: '+fmt(Math.max(0,total-used))+' / '+fmt(total):'Flash недоступна';
 }catch(error){$('#status').textContent='● Нет связи';$('#flashSpace').textContent='Память: нет связи'}
}
try{selectTab(sessionStorage.getItem('m5txt-tab')||'library',false)}catch(error){selectTab('library',false)}
refresh();updateReader();updateStatus();loadSettings();loadNetwork();setInterval(updateStatus,7000);setInterval(()=>{if(!readerBusy)updateReader()},5000);
</script>
</body></html>
)HTML";

static bool isTxtName(String name) {
    name.toLowerCase();
    return name.endsWith(".txt");
}

static String jsonEscape(const String& input) {
    String out;
    out.reserve(input.length() + 8);
    for (size_t i = 0; i < input.length(); ++i) {
        char c = input[i];
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (static_cast<uint8_t>(c) < 0x20) out += ' ';
        else out += c;
    }
    return out;
}

// Resolve only a path that is currently present in the TXT library. This keeps
// download/preview/delete routes away from arbitrary filesystem paths.
static String pathFromRequest() {
    String path = server.arg("path");
    if (path.isEmpty() || path.indexOf("..") >= 0 ||
        path.indexOf('\\') >= 0 || !isTxtName(path)) return "";
    const std::vector<BookInfo> books = Storage.listBooks();
    for (const BookInfo& book : books) {
        if (book.path == path) return path;
    }
    return "";
}

static String safeDownloadName(const String& path) {
    const int slash = path.lastIndexOf('/');
    String name = slash >= 0 ? path.substring(slash + 1) : path;
    name.replace('"', '_');
    name.replace('\\', '_');
    name.replace('\r', '_');
    name.replace('\n', '_');
    return name;
}

static void sendJson(bool ok, const String& error = "") {
    String body = String("{\"ok\":") + (ok ? "true" : "false");
    if (!error.isEmpty()) body += ",\"error\":\"" + jsonEscape(error) + "\"";
    body += "}";
    server.send(ok ? 200 : 400, "application/json; charset=utf-8", body);
}

static void markUploadFailed(const String& reason) {
    uploadFailed = true;
    uploadRequestFailed = true;
    if (uploadFailureReason.isEmpty()) uploadFailureReason = reason;
}

static void removeUploadTemporaryFile() {
    if (uploadFile) uploadFile.close();
    if (uploadTempPath.isEmpty()) return;
    fs::FS* filesystem = Storage.fsForPath(uploadTempPath);
    if (filesystem) filesystem->remove(Storage.physicalPath(uploadTempPath));
}

static void handleUploadStream() {
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        // The browser sends each file as its own request. This avoids partial
        // multi-part batches leaving the device with ambiguous upload state.
        if (uploadRequestActive) {
            markUploadFailed("Отправляйте файлы по одному запросу");
            return;
        }

        uploadRequestActive = true;
        uploadRequestFailed = false;
        uploadRequestSuccessCount = 0;
        uploadFailureReason = "";
        uploadBytes = 0;
        uploadFailed = false;
        uploadPath = "";
        uploadTempPath = "";

        if (!isTxtName(upload.filename)) {
            markUploadFailed("Поддерживаются только файлы .txt");
            return;
        }

        const String requestedTarget = server.arg("target");
        bool external = requestedTarget == "sd";

        // If Flash is unavailable, automatically use an inserted SD card
        // when the browser has not explicitly selected microSD.
        if (!external && !Storage.flashAvailable() && Storage.externalMounted()) {
            external = true;
        }

        if (external && !Storage.externalMounted()) {
            markUploadFailed("Карта microSD не подключена или недоступна");
            return;
        }
        if (!external && !Storage.flashAvailable()) {
            markUploadFailed("Внутренняя память LittleFS недоступна");
            return;
        }

        uploadPath = Storage.safeBookPath(upload.filename, external);
        if (uploadPath.isEmpty()) {
            markUploadFailed("Не удалось подготовить путь для сохранения файла");
            return;
        }

        uploadTempPath = uploadPath + ".upload";
        fs::FS* targetFs = Storage.fsForPath(uploadTempPath);
        if (!targetFs) {
            markUploadFailed("Выбранное хранилище стало недоступно");
            return;
        }

        const String tempPhysical = Storage.physicalPath(uploadTempPath);
        if (targetFs->exists(tempPhysical)) targetFs->remove(tempPhysical);
        uploadFile = targetFs->open(tempPhysical, FILE_WRITE);
        if (!uploadFile) {
            markUploadFailed("Не удалось создать файл во внутренней памяти или на microSD");
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        uploadBytes += upload.currentSize;
        if (uploadBytes > AppConfig::MAX_BOOK_BYTES) {
            markUploadFailed("Файл превышает допустимый размер 1 МБ");
            removeUploadTemporaryFile();
            return;
        }

        if (!uploadFailed) {
            if (!uploadFile) {
                markUploadFailed("Файл не был открыт для записи");
            } else {
                const size_t written = uploadFile.write(upload.buf, upload.currentSize);
                if (written != upload.currentSize) {
                    markUploadFailed("Не хватает свободного места или произошла ошибка записи");
                    removeUploadTemporaryFile();
                }
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (uploadFile) {
            uploadFile.flush();
            uploadFile.close();
        }

        fs::FS* targetFs = uploadPath.isEmpty() ? nullptr : Storage.fsForPath(uploadPath);
        if (uploadFailed || !targetFs || uploadTempPath.isEmpty()) {
            if (!uploadTempPath.isEmpty()) removeUploadTemporaryFile();
            if (uploadFailureReason.isEmpty()) {
                markUploadFailed("Передача файла завершилась некорректно");
            }
        } else {
            // Preserve an existing book until the temporary file is complete.
            const String finalPhysical = Storage.physicalPath(uploadPath);
            const String tempPhysical = Storage.physicalPath(uploadTempPath);
            const String backupPhysical = Storage.physicalPath(uploadPath + ".bak");
            const bool hadOriginal = targetFs->exists(finalPhysical);

            if (targetFs->exists(backupPhysical)) targetFs->remove(backupPhysical);
            const bool backedUp = !hadOriginal || targetFs->rename(finalPhysical, backupPhysical);
            const bool installed = backedUp && targetFs->rename(tempPhysical, finalPhysical);

            if (!installed) {
                if (targetFs->exists(tempPhysical)) targetFs->remove(tempPhysical);
                if (backedUp && hadOriginal && targetFs->exists(backupPhysical)) {
                    targetFs->rename(backupPhysical, finalPhysical);
                }
                markUploadFailed("Не удалось завершить сохранение. Проверьте свободную память");
            } else {
                ++uploadRequestSuccessCount;
                if (hadOriginal && targetFs->exists(backupPhysical)) {
                    targetFs->remove(backupPhysical);
                }
            }
        }

        uploadPath = "";
        uploadTempPath = "";
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        removeUploadTemporaryFile();
        markUploadFailed("Передача прервана. Проверьте Wi-Fi и повторите загрузку");
        uploadPath = "";
        uploadTempPath = "";
        uploadRequestActive = false;
    }
}

static void handleBookText(bool download) {
    const String path = pathFromRequest();
    if (path.isEmpty()) { server.send(404, "text/plain; charset=utf-8", "TXT file not found"); return; }
    fs::FS* filesystem = Storage.fsForPath(path);
    if (!filesystem) { server.send(404, "text/plain; charset=utf-8", "Storage unavailable"); return; }
    File file = filesystem->open(Storage.physicalPath(path), FILE_READ);
    if (!file || file.isDirectory()) { server.send(404, "text/plain; charset=utf-8", "TXT file not found"); return; }
    server.sendHeader("Cache-Control", "no-store");
    if (download) {
        server.sendHeader("Content-Disposition", "attachment; filename=\"" + safeDownloadName(path) + "\"");
    } else {
        server.sendHeader("Content-Disposition", "inline; filename=\"" + safeDownloadName(path) + "\"");
    }
    server.streamFile(file, "text/plain; charset=utf-8");
    file.close();
}

static void sendReaderState() {
    if (!Reader.hasBook()) {
        server.send(200, "application/json; charset=utf-8",
                    R"({"open":false,"title":"","page":0,"pages":0,"progress":0})");
        return;
    }
    String body = String(R"({"open":true,"title":")") + jsonEscape(Reader.title()) +
                  R"(","path":")" + jsonEscape(Reader.currentPath()) +
                  R"(","page":)" + String(Reader.pageIndex() + 1) +
                  R"(,"pages":)" + String(Reader.pageCount()) +
                  R"(,"progress":)" + String(Reader.progressPercent()) + "}";
    server.send(200, "application/json; charset=utf-8", body);
}

static bool enableWiFiAP() {
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    IPAddress ip(192, 168, 4, 1);
    IPAddress gateway(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);
    WiFi.softAPConfig(ip, gateway, subnet);
    wifiEnabled = WiFi.softAP(AppConfig::WIFI_SSID, AppConfig::WIFI_PASSWORD,
                              AppConfig::WIFI_CHANNEL, false, AppConfig::WIFI_MAX_CLIENTS);
    if (!wifiEnabled) WiFi.mode(WIFI_OFF);
    return wifiEnabled;
}

void startWiFiAndWeb() {
    enableWiFiAP();
    server.on("/", HTTP_GET, []() {
        server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
    });
    server.on("/api/network", HTTP_GET, []() {
        String body = String(R"({"ssid":")") + AppConfig::WIFI_SSID + R"(","password":")" + AppConfig::WIFI_PASSWORD + R"(","ip":")" + AppConfig::WIFI_IP + R"(","enabled":)" + String(wifiEnabled ? "true" : "false") + "}";
        server.sendHeader("Cache-Control", "no-store");
        server.send(200, "application/json; charset=utf-8", body);
    });
    server.on("/api/wifi/off", HTTP_POST, []() {
        server.send(200, "application/json; charset=utf-8", R"({"ok":true})");
        wifiShutdownPending = true;
        wifiShutdownAt = millis() + 1000;
    });
    server.on("/api/status", HTTP_GET, []() {
        String body = String(R"({"storage":")") + jsonEscape(Storage.storageName()) +
                      R"(,"flash":)" + String(Storage.flashAvailable() ? "true" : "false") +
                      R"(,"sd":)" + String(Storage.externalMounted() ? "true" : "false") +
                      R"(,"clients":)" + String(WiFi.softAPgetStationNum()) +
                      R"(,"flashTotal":)" + String(static_cast<uint32_t>(Storage.flashTotalBytes())) +
                      R"(,"flashUsed":)" + String(static_cast<uint32_t>(Storage.flashUsedBytes())) + "}";
        server.send(200, "application/json; charset=utf-8", body);
    });
    server.on("/api/books", HTTP_GET, []() {
        const std::vector<BookInfo> books = Storage.listBooks();
        size_t flashCount = 0;
        size_t sdCount = 0;
        String body = String(R"({"storage":")") + jsonEscape(Storage.storageName()) + R"(","books":[)";
        for (size_t i = 0; i < books.size(); ++i) {
            if (i) body += ',';
            const bool sd = books[i].path.startsWith("/sd/");
            if (sd) ++sdCount; else ++flashCount;
            body += String(R"({"path":")") + jsonEscape(books[i].path) +
                    R"(","title":")" + jsonEscape(books[i].title) +
                    R"(","source":")" + String(sd ? "microSD" : "Flash") +
                    R"(","size":)" + String(static_cast<uint32_t>(books[i].size)) + "}";
        }
        body += String(R"(],"flashCount":)") + String(flashCount) +
                R"(,"sdCount":)" + String(sdCount) + "}";
        server.send(200, "application/json; charset=utf-8", body);
    });
    server.on("/api/open", HTTP_POST, []() {
        const String path = pathFromRequest();
        if (path.isEmpty()) { sendJson(false, "Файл не найден"); return; }
        pendingBookPath = path;
        sendJson(true);
    });
    server.on("/api/preview", HTTP_GET, []() { handleBookText(false); });
    server.on("/api/download", HTTP_GET, []() { handleBookText(true); });
    server.on("/api/delete", HTTP_POST, []() {
        const String path = pathFromRequest();
        if (path.isEmpty()) { sendJson(false, "Некорректный путь"); return; }
        const bool wasOpen = path == Reader.currentPath();
        const bool ok = Storage.removeBook(path);
        if (ok) { refreshBookList(); if (!isReaderScreen()) drawLibraryScreen(); }
        if (ok && wasOpen) {
            Reader.close();
            Storage.saveLastBook("", 0);
            returnToLibrary();
        }
        sendJson(ok, ok ? "" : "Не удалось удалить файл");
    });
    server.on("/api/settings", HTTP_GET, []() {
        const ReaderSettingsData settings = getReaderSettings();
        String body = String(R"({"brightness":)") + String(settings.brightness) +
                      R"(,"textScale":)" + String(settings.textScale, 1) +
                      R"(,"darkPaper":)" + String(settings.darkPaper ? "true" : "false") + "}";
        server.send(200, "application/json; charset=utf-8", body);
    });
    server.on("/api/settings", HTTP_POST, []() {
        const String brightnessValue = server.arg("brightness");
        const String scaleValue = server.arg("scale");
        const String darkValue = server.arg("dark");
        char* brightnessEnd = nullptr;
        const long parsedBrightness = strtol(brightnessValue.c_str(), &brightnessEnd, 10);
        const bool validBrightness = !brightnessValue.isEmpty() &&
                                     brightnessEnd == brightnessValue.c_str() + brightnessValue.length();
        const bool validScale = scaleValue == "1" || scaleValue == "1.1" ||
                                scaleValue == "1.2" || scaleValue == "1.3";
        if (!server.hasArg("brightness") || !server.hasArg("scale") ||
            !validBrightness || !validScale ||
            (darkValue != "0" && darkValue != "1")) {
            sendJson(false, "Некорректные параметры настроек");
            return;
        }
        const String currentPath = Reader.currentPath();
        const uint32_t currentPage = Reader.pageIndex();
        const int brightness = static_cast<int>(parsedBrightness);
        const float scale = scaleValue.toFloat();
        if (!updateReaderSettings(brightness, scale, darkValue == "1")) {
            sendJson(false, "Яркость должна быть от 30 до 255");
            return;
        }
        // Re-open the current book when typography changes so pagination
        // is recalculated for the new font scale without losing the page.
        if (isReaderScreen() && !currentPath.isEmpty()) {
            if (Reader.open(currentPath)) Reader.setPage(currentPage);
            drawReaderScreen();
        }
        sendJson(true);
    });
    server.on("/api/reader", HTTP_GET, []() { sendReaderState(); });
    server.on("/api/reader/next", HTTP_POST, []() {
        if (!Reader.hasBook()) { sendJson(false, "Нет открытой книги"); return; }
        Reader.nextPage(); drawReaderScreen(); sendJson(true);
    });
    server.on("/api/reader/prev", HTTP_POST, []() {
        if (!Reader.hasBook()) { sendJson(false, "Нет открытой книги"); return; }
        Reader.previousPage(); drawReaderScreen(); sendJson(true);
    });
    server.on("/api/reader/goto", HTTP_POST, []() {
        if (!Reader.hasBook()) { sendJson(false, "Нет открытой книги"); return; }
        const String value = server.arg("page");
        if (value.isEmpty()) { sendJson(false, "Не указан номер страницы"); return; }
        const long page = value.toInt();
        if (page < 1 || page > static_cast<long>(Reader.pageCount())) {
            sendJson(false, "Номер страницы вне диапазона");
            return;
        }
        Reader.setPage(static_cast<uint32_t>(page - 1));
        drawReaderScreen(); sendJson(true);
    });
    server.on("/api/reader/home", HTTP_POST, []() {
        if (!Reader.hasBook()) { sendJson(false, "Нет открытой книги"); return; }
        returnToLibrary(); sendJson(true);
    });
    server.on("/api/upload", HTTP_POST, []() {
        const uint16_t uploaded = uploadRequestSuccessCount;
        const bool failed = uploadRequestFailed || uploaded == 0;
        String error = uploadFailureReason;
        if (error.isEmpty() && uploaded == 0) error = "Устройство не получило TXT-файл";

        if (uploaded > 0) {
            refreshBookList();
            if (!isReaderScreen()) drawLibraryScreen();
        }

        uploadRequestActive = false;
        uploadRequestFailed = false;
        uploadRequestSuccessCount = 0;
        uploadFailed = false;
        uploadBytes = 0;
        uploadPath = "";
        uploadTempPath = "";
        uploadFailureReason = "";

        String body = String(R"({"ok":)") + (failed ? "false" : "true") +
                      R"(,"uploaded":)" + String(uploaded);
        if (failed) body += String(R"(,"error":")") + jsonEscape(error) + "\"";
        body += "}";
        server.send(failed ? 400 : 200, "application/json; charset=utf-8", body);
    }, handleUploadStream);
    server.onNotFound([]() {
        server.send(404, "text/plain; charset=utf-8", "Not found. Open http://192.168.4.1/");
    });
    server.begin();
    Serial.printf("Reader AP: %s / %s\n", AppConfig::WIFI_SSID, AppConfig::WIFI_PASSWORD);
    Serial.println("Web interface: http://192.168.4.1/");
}

void handleWebServer() {
    if (wifiEnabled) server.handleClient();
    if (wifiShutdownPending && static_cast<int32_t>(millis() - wifiShutdownAt) >= 0) {
        wifiShutdownPending = false;
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_OFF);
        wifiEnabled = false;
        Serial.println("Wi-Fi AP disabled; hold KEY2 in library to re-enable");
        if (!isReaderScreen()) drawLibraryScreen();
    }
}

bool toggleWiFi() {
    wifiShutdownPending = false;
    if (wifiEnabled) { WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); wifiEnabled = false; }
    else return enableWiFiAP();
    return wifiEnabled;
}

bool wifiIsEnabled() { return wifiEnabled; }

bool takePendingBook(String& path) {
    if (pendingBookPath.isEmpty()) return false;
    path = pendingBookPath;
    pendingBookPath = "";
    return true;
}

uint8_t connectedClients() { return static_cast<uint8_t>(WiFi.softAPgetStationNum()); }
