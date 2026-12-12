const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 check:'M5 12l4 4L19 6',cross:'m6 6 12 12M18 6 6 18',up:'M12 16V4m-5 5 5-5 5 5M4 16v4h16v-4',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
function svg(key){return '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[key]+'"/></svg>'}
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))

const items = Array.isArray(window.catalogo) ? window.catalogo : [];
const totalFrames = 24;
const defaultFrame = 2;
const storageKey = 'fuga.equipamento-regras.v3';
const verdicts = {pending: 'Regra por rever', approved: 'Aprovada', rejected: 'Reprovada', shelved:'Em reserva'};
const rarities = {
  'Comum': 'common', 'Pouco comum': 'uncommon', 'Raro': 'rare', 'Épico': 'epic', 'Lendário': 'legendary'
};

function normalizeRecord(record) {
  const validVerdict = record?.verdict === 'shelved' || record?.verdict === 'approved' || record?.verdict === 'rejected';
  return {
    verdict: validVerdict ? record.verdict : 'pending',
    notes: typeof record?.notes === 'string' ? record.notes.slice(0, 2000) : ''
  };
}

function normalizeReview(input) {
  return Object.fromEntries(items.filter(item => Object.hasOwn(input, item.id))
    .map(item => [item.id, normalizeRecord(input[item.id])]));
}

let review = Object.fromEntries(items.map(o=>[o.id,{verdict:o.fase==='Em reserva'?'shelved':'approved',notes:''}]));
try {
  const saved = JSON.parse(localStorage.getItem(storageKey));
  if (saved && typeof saved === 'object') review = {...review,...normalizeReview(saved)};
} catch {
  $('save-hint').textContent = 'Se o navegador bloquear a gravação, exporta as decisões na Coleção.';
}

function storeReview() {
  try {
    localStorage.setItem(storageKey, JSON.stringify(review));
    $('save-hint').textContent = 'As decisões e as notas são guardadas neste navegador.';
  } catch {
    $('save-hint').textContent = 'A gravação neste navegador está indisponível. Exporta as decisões na Coleção.';
  }
}

function buttonState(id, active) {
  $(id).classList.toggle('on', active);
  $(id).setAttribute('aria-pressed', String(active));
}

function pill(element, text, color) {
  element.className = 'pill ' + color;
  element.textContent = text;
}

const hero = $('hero');
const orbit = $('orbit');
let index = 0, frame = defaultFrame, zoom = 1, tx = 0, ty = 0, drag = null, loop = 0, serial = 0;
const wrap = (number, count) => ((number % count) + count) % count;
const imagePath = (item, view) => item.id + '/' + view + '.webp';

let previous=false
const versionPath=(item,view)=>previous?'antes/'+imagePath(item,view):imagePath(item,view)
function variant(old,redraw=true){
  previous=old
  for(const id of ['before','after'])buttonState(id,(id==='before')===old)
  if(redraw){updateLink(false);draw(frame)}
}
$('before').onclick=()=>variant(true)
$('after').onclick=()=>variant(false)
function draw(nextFrame) {
  frame = nextFrame;
  const item = items[index];
  const token = ++serial;
  const image = new Image();
  image.onload = () => {
    if (token !== serial) return;
    hero.src = image.src;
    hero.hidden = false;
    $('render-error').hidden = true;
    if (frame < totalFrames) {
      for (const step of [1, -1, 2]) {
        const next = new Image();
        next.src = versionPath(item, wrap(frame + step, totalFrames));
      }
    }
  };
  image.onerror = () => {
    if (token !== serial) return;
    hero.hidden = true;
    $('render-error').hidden = false;
    stop();
  };
  image.src = versionPath(item, nextFrame);
}

function layout() {
  const w = orbit.clientWidth, h = orbit.clientHeight;
  const size = Math.min(w * 1.04, h * 1.14, 880);
  const maxX = Math.max(0, (size * zoom - w * .55) / 2);
  const maxY = Math.max(0, (size * zoom - h * .55) / 2);
  tx = Math.max(-maxX, Math.min(tx, maxX));
  ty = Math.max(-maxY, Math.min(ty, maxY));
  hero.style.width = size + 'px';
  hero.style.height = size + 'px';
  hero.style.left = '50%';
  hero.style.top = '50%';
  hero.style.transform = 'translate(-50%, -50%) translate(' + tx + 'px,' + ty + 'px) scale(' + zoom + ')';
}

function setZoom(nextZoom) {
  zoom = Math.max(.75, Math.min(3, nextZoom));
  if (zoom <= 1) tx = ty = 0;
  $('scale').textContent = Math.round(zoom * 100) + '%';
  $('hint').lastElementChild.textContent = zoom > 1 ? 'Arrasta para deslocar' : 'Arrasta para rodar';
  layout();
}

function styleView(key) {
  for (const view of ['spin', 'side', 'top']) buttonState(view, key === view);
}

function changeView(key) {
  stop();
  styleView(key);
  setZoom(1);
  draw(key === 'side' ? 24 : key === 'top' ? 25 : defaultFrame);
}

function turn(delta) {
  styleView('spin');
  draw(wrap((frame >= totalFrames ? 0 : frame) + delta, totalFrames));
}

function stop() {
  clearInterval(loop);
  loop = 0;
  buttonState('play', false);
  $('play').innerHTML = svg('play');
  $('play').title = 'Rodar automaticamente';
  $('play').setAttribute('aria-label', $('play').title);
}

function autoplay() {
  if (loop) return stop();
  if (frame >= totalFrames) changeView('spin');
  buttonState('play', true);
  $('play').innerHTML = svg('pause');
  $('play').title = 'Pausar';
  $('play').setAttribute('aria-label', 'Pausar');
  loop = setInterval(() => {
    if (hero.src.endsWith(versionPath(items[index], frame))) turn(1);
  }, 135);
}

function full() {
  const active = document.body.classList.toggle('full');
  $('full').innerHTML = svg(active ? 'exit' : 'full');
  $('full').title = active ? 'Repor vista' : 'Expandir vista';
  $('full').setAttribute('aria-label', $('full').title);
  $('full').setAttribute('aria-pressed', String(active));
  layout();
}

function currentReview() {
  return normalizeRecord(review[items[index].id]);
}

function paintReview(replaceNotes = false) {
  const {verdict, notes} = currentReview();
  pill($('verdict'), verdict==='approved'?'Regra aprovada':verdicts[verdict], verdict);
  buttonState('approve', verdict === 'approved');
  buttonState('reject', verdict === 'rejected');
  $('undo').disabled = verdict === 'pending';
  if (replaceNotes) $('notes').value = notes;
  [...$('rail').children].forEach((button, position) => {
    const status = review[items[position].id]?.verdict || 'pending';
    if (status === 'pending') delete button.dataset.verdict;
    else button.dataset.verdict = status;
    button.setAttribute('aria-label', items[position].nome + ' · ' + verdicts[status]);
  });
}

function updateLink(collectionOpen) {
  const download = $('download');
  const label = collectionOpen ? 'Descarregar o inventário CSV' : 'Descarregar o modelo 3D selecionado';
  download.href = collectionOpen ? 'inventario.csv' : (previous?'antes/':'')+'modelos/' + items[index].id + '.glb';
  download.querySelector('span').textContent = collectionOpen ? 'CSV' : 'GLB';
  download.title = label;
  download.setAttribute('aria-label', label);
}

function select(position, updateHash = true) {
  index = wrap(position, items.length);
  const item = items[index];
  $('number').textContent = item.categoria + ' · ' + String(index + 1).padStart(2, '0') + ' / ' + String(items.length).padStart(2, '0');
  $('name').textContent = item.nome;
  $('finish').textContent = item.tipo;
  $('description').textContent = item.frase;
  variant(false,false)
  $('compare').hidden=!item.detalhe
  $('engine').hidden=!!item.detalhe
  $('trim').hidden=!item.detalhe
  $('texture').textContent=item.detalhe
  $('effect').textContent=(item.fase==='Em reserva'?'Conceito em reserva · ':item.condicao==='Condicional'?'Condicional · ':'')+item.efeito
  $('move').hidden=!item.movimento && item.fase!=='Em reserva'
  $('move').textContent=item.movimento?(item.categoria==='Coletes'?'Vestir · ':'Aplicar · ')+item.movimento+'. '+(item.raridade==='Épico'||item.raridade==='Lendário'?'Podes andar, sem correr.':'Tens de parar até concluir.'):'Fora da carga e da implementação prevista.'
  $('demo').hidden=item.fase==='Em reserva'
  document.querySelector('#dossier details').open=false
  $('limit').textContent=item.limite;
  $('cost').textContent=item.categoria==='Coletes'?'Tronco':item.categoria==='Mochilas'?'Costas':item.v+(item.v===1?' espaço':' espaços');
  $('demo').textContent= ['lata','socorro','penso'].includes(item.id)?'Comparar curas':['bule','cantaro'].includes(item.id)?'Testar corrida':['navegante','fonia'].includes(item.id)?'Comparar orientação':'Experimentar carga';
  $('use').textContent = item.uso;
  pill($('rarity'), item.raridade, 'rarity-' + rarities[item.raridade]);
  hero.alt = 'Estudo 3D · ' + item.nome;
  hero.hidden = true;
  $('render-error').hidden = true;
  updateLink(false);
  [...$('rail').children].forEach((button, i) => {
    button.classList.toggle('on', i === index);
    button.setAttribute('aria-pressed', String(i === index));
  });
  const button = $('rail').children[index];
  $('rail').scrollLeft += button.getBoundingClientRect().left - $('rail').getBoundingClientRect().left
    - ($('rail').clientWidth - button.clientWidth) / 2;
  paintReview(true);
  changeView('spin');
  if (updateHash && location.hash !== '#' + item.id) history.replaceState(null, '', '#' + item.id);
}

function makeTile(item, position, inCollection) {
  const tile = document.createElement('button');
  tile.className = 'item';
  const thumbnail = document.createElement('img');
  thumbnail.src = imagePath(item, defaultFrame);
  thumbnail.alt = '';
  thumbnail.loading = inCollection ? 'lazy' : 'eager';
  const title = document.createElement('span');
  title.className = 'item-title';
  title.textContent = item.nome;
  const category = document.createElement(inCollection ? 'span' : 'small');
  category.className = inCollection ? 'card-category' : 'rail-category';
  category.textContent = inCollection ? item.efeito : item.categoria;
  tile.append(thumbnail, title, category);
  if (inCollection) {
    const cardMeta = document.createElement('div');
    cardMeta.className = 'card-meta';
    const rarity = document.createElement('span'), status = document.createElement('span');
    const verdict = review[item.id]?.verdict || 'pending';
    pill(rarity, item.raridade, 'rarity-' + rarities[item.raridade]);
    pill(status, verdicts[verdict], verdict);
    cardMeta.append(rarity, status);
    tile.append(cardMeta);
  }
  tile.onclick = () => {
    if (inCollection) collection(false);
    select(position);
    if (inCollection) $('one').focus({preventScroll: true});
  };
  return tile;
}

const filters = ['category-filter', 'rarity-filter', 'review-filter'];
function paintCollection() {
  const [category, rarity, verdict] = filters.map(id => $(id).value);
  let approved = 0, rejected = 0, shelved = 0;
  const tiles = [];
  items.forEach((item, position) => {
    const status = review[item.id]?.verdict || 'pending';
    if (status === 'approved') approved++;
    if (status === 'rejected') rejected++; if(status==='shelved')shelved++;
    if ((!category || item.categoria === category) && (!rarity || item.raridade === rarity) && (!verdict || status === verdict)) {
      tiles.push(makeTile(item, position, true));
    }
  });
  $('grid').replaceChildren(...tiles);
  $('summary').textContent = items.length + ' regras  ·  ' + approved + ' aprovadas  ·  ' + rejected + ' reprovadas  ·  ' + shelved+' em reserva  ·  ' + (items.length - approved - rejected - shelved) + ' por rever';
  $('results').textContent = tiles.length + ' de ' + items.length + ' peças';
  $('clear').hidden = !(category || rarity || verdict);
  $('empty-grid').hidden = tiles.length > 0;
}

function collection(active) {
  stop();
  $('collection').hidden = !active;
  $('inspection').hidden = active;
  $('rail').hidden = active;
  updateLink(active);
  buttonState('one', !active);
  buttonState('all', active);
  if (active) paintCollection();
  else layout();
  window.scrollTo(0, 0);
}

function exportList(){
  const columns = ['id','nome','categoria','raridade','tipo','arte','movimento','efeito','espaço','frase','uso','limite','estado','notas'];
  const quote = value => {
    const safe = /^\s*[=+@-]/.test(value) ? "'" + value : value;
    return '"' + safe.replaceAll('"','""') + '"';
  };
  const rows = items.map(item=>{
    const vote=normalizeRecord(review[item.id]);
    const row={...item,espaço:item.categoria==='Mochilas'?item.efeito:item.categoria==='Coletes'?'Equipado':String(item.v),estado:verdicts[vote.verdict],notas:vote.notes};
    return columns.map(k=>quote(row[k])).join(';');
  });
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob(['\ufeff'+[columns.join(';'),...rows].join('\r\n')],{type:'text/csv;charset=utf-8'}));
  a.download='fuga-regras-revisao.csv';
  document.body.append(a);
  a.click();
  a.remove();
  setTimeout(()=>URL.revokeObjectURL(a.href),2000);
}
$('list-review').onclick=exportList;

function exportReview() {
  const payload = {
    catalogo: 'fuga-regras-da-baia-03',
    versao: 1,
    itens: review
  };
  const url = URL.createObjectURL(new Blob([JSON.stringify(payload, null, 2) + '\n'], {type: 'application/json'}));
  const link = document.createElement('a');
  link.href = url;
  link.download = 'fuga-regras-decisoes.json';
  document.body.append(link);
  link.click();
  link.remove();
  setTimeout(() => URL.revokeObjectURL(url), 2000);
}

async function importReview() {
  const input = $('import-file');
  const file = input.files[0];
  if (!file) return;
  const feedback = $('import-feedback');
  try {
    const data = JSON.parse(await file.text());
    if (data.catalogo !== 'fuga-regras-da-baia-03' || data.versao !== 1
        || !data.itens || typeof data.itens !== 'object' || Array.isArray(data.itens)) {
      throw new Error('Invalid review file');
    }
    const imported = normalizeReview(data.itens);
    review = {...review, ...imported};
    storeReview();
    paintReview(true);
    paintCollection();
    const count = Object.keys(imported).length;
    feedback.textContent = count === 1 ? 'Revisão importada para 1 peça.' : 'Revisão importada para ' + count + ' peças.';
  } catch {
    feedback.textContent = 'Escolhe um JSON exportado por esta galeria.';
  } finally {
    feedback.hidden = false;
    input.value = '';
  }
}

function changeVerdict(verdict) {
  review[items[index].id] = {...currentReview(), verdict};
  storeReview();
  paintReview();
}

function selectHash() {
  const position = items.findIndex(item => '#' + item.id === (location.hash||'#mareta'));
  if ($('inspection').hidden) collection(false);
  select(Math.max(0, position));
}

if (!items.length) {
  $('catalog-error').hidden = false;
  $('inspection').hidden = true;
  $('rail').hidden = true;
  $('one').disabled = true;
  $('all').disabled = true;
} else {
  for (const [position, item] of items.entries()) $('rail').append(makeTile(item, position, false));
  for (const category of new Set(items.map(item => item.categoria))) $('category-filter').append(new Option(category));
  for (const rarity of Object.keys(rarities)) $('rarity-filter').append(new Option(rarity));
  for (const id of filters) $(id).onchange = paintCollection;
  $('clear').onclick = () => {
    for (const id of filters) $(id).value = '';
    paintCollection();
    $('category-filter').focus();
  };
  $('approve').onclick = () => changeVerdict('approved');
  $('reject').onclick = () => changeVerdict('rejected');
  $('undo').onclick = () => {
    changeVerdict('pending');
    $('approve').focus();
  };
  $('notes').oninput = () => {
    review[items[index].id] = {...currentReview(), notes: $('notes').value};
    storeReview();
  };
  $('export').onclick = exportReview;
  $('import').onclick = () => $('import-file').click();
  $('import-file').onchange = importReview;
  for (const key of ['spin', 'side', 'top']) $(key).onclick = () => changeView(key);
  $('prev').onclick = () => select(index - 1);
  $('next').onclick = () => select(index + 1);
  $('one').onclick = () => collection(false);
  $('all').onclick = () => collection(true);
  $('minus').onclick = () => setZoom(zoom - .25);
  $('plus').onclick = () => setZoom(zoom + .25);
  $('scale').onclick = () => setZoom(1);
  $('play').onclick = autoplay;
  $('full').onclick = full;

  orbit.onpointerdown = event => {
    if (event.button !== 0) return;
    stop();
    orbit.setPointerCapture(event.pointerId);
    drag = {x: event.clientX, y: event.clientY, frame: frame >= totalFrames ? 0 : frame, tx, ty, id: event.pointerId};
  };
  orbit.onpointermove = event => {
    if (!drag || drag.id !== event.pointerId) return;
    const dx = event.clientX - drag.x, dy = event.clientY - drag.y;
    if (zoom > 1 && !event.shiftKey) {
      tx = drag.tx + dx;
      ty = drag.ty + dy;
      layout();
      return;
    }
    if (Math.abs(dx) > 3) {
      styleView('spin');
      const next = wrap(drag.frame + Math.round(dx / Math.min(22, orbit.clientWidth / totalFrames)), totalFrames);
      if (frame !== next) draw(next);
    }
  };
  orbit.onlostpointercapture = () => { drag = null; };
  orbit.ondblclick = () => setZoom(zoom === 1 ? 1.75 : 1);
  orbit.addEventListener('wheel', event => {
    event.preventDefault();
    setZoom(zoom - Math.sign(event.deltaY) * .25);
  }, {passive: false});

  window.addEventListener('keydown', event => {
    if (event.ctrlKey || event.metaKey || event.altKey || event.target.closest('input,textarea,select')) return;
    if (event.key === 'Escape') {
      if (document.body.classList.contains('full')) full();
      else if (!$('collection').hidden) collection(false);
      else changeView('spin');
      return;
    }
    if ($('inspection').hidden) return;
    if (event.key === 'ArrowRight' || event.key === 'ArrowLeft') {
      event.preventDefault();
      const direction = event.key === 'ArrowRight' ? 1 : -1;
      stop();
      if (event.shiftKey) turn(direction);
      else select(index + direction);
    }
    if (event.key === '+' || event.key === '-') setZoom(zoom + (event.key === '+' ? .25 : -.25));
    if (event.code === 'Space' && !event.target.closest('button,a')) {
      event.preventDefault();
      autoplay();
    }
  });
  window.addEventListener('hashchange', selectHash);
  window.addEventListener('resize', layout);
  new ResizeObserver(layout).observe(orbit);
  document.addEventListener('visibilitychange', () => { if (document.hidden) stop(); });
  selectHash();
}




