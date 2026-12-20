// Shadyport · KA-47 · Estudo 01 — visor 3D (base Estaleiro 07) com painel de ações e audição.
import * as THREE from 'three'
import { GLTFLoader } from './vendor/GLTFLoader.js'

const $ = id => document.getElementById(id)
const shapes = {
  box: 'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
  grid: 'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
  down: 'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5', left: 'M15 5l-7 7 7 7', right: 'M9 5l7 7-7 7',
  play: 'M6 4v16l13-8Z', pause: 'M8 5v14m8 0V5', minus: 'M5 12h14', plus: 'M5 12h14M12 5v14',
  full: 'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6', exit: 'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
  drag: 'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
  aperture: 'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10',
  replay: 'M4 12a8 8 0 1 0 2.4-5.7M4 4v5h5'
}
const svg = k => '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="' + shapes[k] + '"/></svg>'
const icon = (el, k) => { el.querySelector('svg')?.remove(); el.insertAdjacentHTML('afterbegin', svg(k)) }
document.querySelectorAll('[data-icon]').forEach(el => el.insertAdjacentHTML('afterbegin', svg(el.dataset.icon)))
const fmt = s => s.toFixed(3).replace('.', ',') + ' s'

// ---------------------------------------------------------------- dados
const OBJECTS = [
  { id: 'ka47', name: 'KA-47', tag: 'Nova', finish: 'Rifle automático de madeira e aço · 88 cm · 14 710 faces · carregador e alavanca separados', file: 'modelos/KA47.glb', source: 'Blender · Tripo' },
  { id: 'ka47-pecas', name: 'KA-47 · peças', tag: 'Peças', finish: 'Carregador curvo e alavanca de armar afastados do corpo, com os pivôs usados na recarga e no disparo', file: 'modelos/KA47.glb', source: 'Blender · Tripo', exploded: true },
  { id: 'ka47-anterior', name: 'KA-47 anterior', tag: 'Referência', finish: 'Carabina de rajada atual · 92,3 cm · 14 712 faces · para comparar escala e silhueta', file: 'modelos/KA47-anterior.glb', source: 'Estaleiro · modelo em jogo', old: true },
]
const SHOT_DT = 0.1 // 600 rpm
const ACTIONS = [
  { id: 'disparo', name: 'Disparo', key: '1', len: 0.62, shots: [0.06] },
  { id: 'rajada', name: 'Automático', key: '2', len: 1.5, shots: Array.from({ length: 10 }, (_, i) => 0.06 + i * SHOT_DT) },
  { id: 'vazio', name: 'Vazio', key: '3', len: 0.45, shots: [] },
  { id: 'recarga', name: 'Recarga', key: '4', len: 1.5, shots: [], contacts: [0.292, 0.958] },
]
const PROPS = [
  { id: 'direto', name: 'Direto', key: 'Q', note: 'Tomada aparada, sem processamento: ataque e cauda tal como saíram.' },
  { id: 'cinema', name: 'Cinema', key: 'W', note: 'Grave reforçado abaixo de 160 Hz e uma sala curta.' },
  { id: 'doca', name: 'Doca', key: 'E', note: 'Eco de chapa do cais a 95 ms, abafado a 2,8 kHz.' },
  { id: 'fundicao', name: 'Fundição', key: 'R', note: '<b>Aprovada</b> (disparo e vazio): corpo médio (380–950 Hz) saturado e cauda de 0,32 s.' },
  { id: 'curto', name: 'Curto', key: 'T', note: 'Sem grave abaixo de 90 Hz e cauda de 180 ms, a pensar na cadência automática.' },
  { id: 'anterior', name: 'Anterior', key: 'A', ref: true, note: 'Referência: o som que a KA-47 tem hoje (fora das cinco propostas).' },
]
// Na recarga as propostas são a seleção do Direto 06 (o Direto é o aprovado).
const RELOAD = { direto: 'direto', cinema: 'cinema', doca: 'polpa', fundicao: 'trinco', curto: 'camurca', anterior: 'anterior' }
const RELOAD_NAMES = { direto: 'Direto 06', cinema: 'Cinema', doca: 'Polpa', fundicao: 'Trinco', curto: 'Camurça', anterior: 'Anterior' }
const TAKES = [
  { id: 'b', name: 'Tomada B', key: '7', note: 'Alternativa. Decai sem segundo golpe; −20 dB aos 122 ms, antes do tiro seguinte a 600 rpm.' },
  { id: 'a', name: 'Tomada A', key: '8', note: 'Aprovada, com Fundição. Ataque seco (2 ms), com um repique da caixa aos 60 ms.' },
  { id: 'c', name: 'Tomada C', key: '9', note: 'Segundo golpe aos 60–80 ms ao nível do primeiro: soa a tiro duplo. Não recomendada.' },
]
// Contactos: os aprovados vêm do banco Estalo/Polpa; os outros são derivados aqui por filtros (ponto amarelo).
const CONTACTS = [
  { id: 'ar', name: 'Ar', mix: [] },
  { id: 'person', name: 'Personagem', mix: [{ b: 'person' }] },
  { id: 'wall', name: 'Parede', mix: [{ b: 'wall' }] },
  { id: 'metal', name: 'Metal', mix: [{ b: 'metal' }] },
  { id: 'wood', name: 'Madeira', mix: [{ b: 'wood' }] },
  { id: 'glass', name: 'Vidro', mix: [{ b: 'glass' }] },
  { id: 'head', name: 'Cabeça', mix: [{ b: 'head' }] },
  { id: 'body', name: 'Corpo', mix: [{ b: 'body' }] },
  { id: 'protecao', name: 'Proteção', d: 1, mix: [{ b: 'metal', rate: .8, lp: 2500, g: .8 }, { b: 'body', g: .6 }] },
  { id: 'pedra', name: 'Pedra', d: 1, mix: [{ b: 'wall', rate: .82, lp: 3000 }] },
  { id: 'desconhecido', name: 'Desconhecido', d: 1, mix: [{ b: 'wall', lp: 1800, g: .55 }, { b: 'metal', rate: .7, lp: 1800, g: .35 }] },
  { id: 'chapa', name: 'Chapa', d: 1, mix: [{ b: 'metal', rate: 1.25, hp: 600, g: .9 }] },
  { id: 'janela', name: 'Janela', d: 1, mix: [{ b: 'glass', rate: .78, lp: 4200, g: .85 }, { b: 'wall', lp: 900, g: .3 }] },
  { id: 'pneu', name: 'Pneu', d: 1, mix: [{ b: 'body', rate: .62, lp: 700 }] },
  { id: 'farol', name: 'Farol', d: 1, mix: [{ b: 'glass', rate: 1.2, hp: 1200, g: .7 }, { b: 'wood', rate: 1.4, hp: 400, g: .4 }] },
]
const ISOLATE = [{ id: 'all', name: 'Combinado' }, { id: 'gun', name: 'Só arma' }, { id: 'hit', name: 'Só impacto' }]
const IMPACT_DELAY = 0.09, TARGET_DB = -16

const st = { obj: 0, action: 0, prop: 'fundicao', take: 'a', contact: 'wall', iso: 'all', loop: false, seq: false, speed: 1, vol: .8, mute: false, level: true }

// ---------------------------------------------------------------- áudio
const ac = new AudioContext()
const master = ac.createGain(); master.connect(ac.destination)
const buffers = {}
// Os ficheiros vêm embutidos em dados.js (a página abre por file://, sem servidor); sem eles, lê-os por fetch.
async function bytes(url) {
  const b64 = window.KA47_FILES?.[url]
  if (b64) { const s = atob(b64), u = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i); return u.buffer }
  const r = await fetch(url); if (!r.ok) throw new Error(url + ' ' + r.status); return r.arrayBuffer()
}
const load = async (key, url) => { // repete com espera: servidores locais simples recusam ligações em rajada
  for (let i = 0; ; i++) {
    try { buffers[key] = await ac.decodeAudioData(await bytes(url)); return }
    catch (e) { if (i >= 5) throw e; await new Promise(r => setTimeout(r, 200 * (i + 1))) }
  }
}
const files = []
for (const p of PROPS.slice(0, 5)) {
  for (const t of TAKES) files.push(['shot-' + p.id + '-' + t.id, 'audio/disparo-' + p.id + '-' + t.id + '.wav'])
  files.push(['dry-' + p.id, 'audio/vazio-' + p.id + '.wav'])
}
files.push(['shot-anterior', 'audio/disparo-anterior.wav'])
for (const r of Object.values(RELOAD)) files.push(['reload-' + r, 'audio/recarga/' + r + '.wav'])
for (const b of ['person', 'wall', 'metal', 'wood', 'glass', 'head', 'body']) for (const i of [0, 1]) files.push(['hit-' + b + '-' + i, 'audio/impactos/' + b + '_' + i + '.wav'])

function loudness(buf) { // potência média das janelas de 50 ms mais fortes (30 %)
  const x = buf.getChannelData(0), n = Math.round(buf.sampleRate * .05), p = []
  for (let i = 0; i + n <= x.length; i += n) { let s = 0; for (let k = i; k < i + n; k++) s += x[k] * x[k]; p.push(s / n) }
  p.sort((a, b) => b - a); const top = p.slice(0, Math.max(1, Math.ceil(p.length * .3)))
  return 10 * Math.log10(top.reduce((a, b) => a + b, 0) / top.length + 1e-12)
}
function gunKey(action, prop) {
  if (action.id === 'recarga') return 'reload-' + RELOAD[prop]
  if (action.id === 'vazio') return prop === 'anterior' ? null : 'dry-' + prop
  return prop === 'anterior' ? 'shot-anterior' : 'shot-' + prop + '-' + st.take
}
const TARGETS = { shot: TARGET_DB, dry: -24, reload: -22 } // o vazio e a recarga ficam abaixo do tiro, como no jogo
function peak(buf) { let m = 0; for (const v of buf.getChannelData(0)) m = Math.max(m, Math.abs(v)); return m }
function gunGainDb(key) {
  if (!st.level || !key) return 0
  const target = TARGETS[key.split('-')[0]], ceiling = 20 * Math.log10(.89 / peak(buffers[key])) // teto de −1 dBFS
  return Math.max(-12, Math.min(12, target - loudness(buffers[key]), ceiling))
}
function events() { // lista de eventos sonoros da ação atual (a mesma para todas as propostas)
  const a = ACTIONS[st.action], key = gunKey(a, st.prop), ev = []
  if (key) {
    const g = Math.pow(10, gunGainDb(key) / 20)
    if (a.id === 'rajada' || a.id === 'disparo') a.shots.forEach(t => ev.push({ t, key, g, kind: 'gun' }))
    else ev.push({ t: a.id === 'vazio' ? .06 : 0, key, g, kind: 'gun' })
  }
  const c = CONTACTS.find(c => c.id === st.contact)
  a.shots.forEach((t, i) => c.mix.forEach(m => ev.push({ t: t + IMPACT_DELAY, key: 'hit-' + m.b + '-' + (i % 2), g: (m.g ?? 1) * .75, rate: m.rate, lp: m.lp, hp: m.hp, kind: 'hit' })))
  return ev
}
async function render(ev, kind) {
  const a = ACTIONS[st.action], len = a.len + .5
  const oc = new OfflineAudioContext(1, Math.ceil(len * 48000), 48000)
  for (const e of ev) {
    if (kind && e.kind !== kind) continue
    const s = oc.createBufferSource(); s.buffer = buffers[e.key]; s.playbackRate.value = e.rate ?? 1
    let node = s
    for (const [type, f] of [['lowpass', e.lp], ['highpass', e.hp]]) if (f) { const bq = oc.createBiquadFilter(); bq.type = type; bq.frequency.value = f; node.connect(bq); node = bq }
    const g = oc.createGain(); g.gain.value = e.g; node.connect(g); g.connect(oc.destination); s.start(e.t)
  }
  return oc.startRendering()
}
const audio = { gun: null, hit: null, all: null, src: null, startAt: 0, offset: 0, playing: false }
async function rebuild() {
  const ev = events()
  ;[audio.gun, audio.hit, audio.all] = await Promise.all([render(ev, 'gun'), render(ev, 'hit'), render(ev)])
  drawWave()
}
function playFrom(offset) {
  stopSource()
  if (ac.state === 'suspended') ac.resume()
  const s = ac.createBufferSource(); s.buffer = audio[st.iso]; s.playbackRate.value = st.speed; s.connect(master)
  s.start(0, offset); audio.src = s; audio.startAt = ac.currentTime; audio.offset = offset; audio.playing = true
  icon($('go'), 'pause')
}
function stopSource() { if (audio.src) { audio.src.onended = null; try { audio.src.stop() } catch { } audio.src.disconnect(); audio.src = null } }
function pause() { audio.offset = now(); stopSource(); audio.playing = false; icon($('go'), 'play') }
const now = () => audio.playing ? Math.min(ACTIONS[st.action].len, audio.offset + (ac.currentTime - audio.startAt) * st.speed) : audio.offset
async function restart() { await rebuild(); playFrom(0) }
function tick() { // fim da ação: ciclo, sequência ou paragem
  if (!audio.playing) return
  if (now() >= ACTIONS[st.action].len) {
    if (st.seq) { setAction((st.action + 1) % ACTIONS.length, true); return }
    if (st.loop) { playFrom(0); return }
    audio.offset = ACTIONS[st.action].len; stopSource(); audio.playing = false; icon($('go'), 'play')
  }
}
function applyVolume() { master.gain.value = st.mute ? 0 : st.vol; $('volv').textContent = Math.round(st.vol * 100) + '%' }

// ---------------------------------------------------------------- forma de onda
const wave = $('wave'), wctx = wave.getContext('2d', { willReadFrequently: true })
function drawWave() {
  const W = wave.width, H = wave.height, a = ACTIONS[st.action], len = a.len
  wctx.clearRect(0, 0, W, H)
  const lane = (buf, color, alpha) => {
    if (!buf) return
    const x = buf.getChannelData(0), n = Math.floor(len * 48000), step = n / W
    wctx.fillStyle = color; wctx.globalAlpha = alpha
    for (let i = 0; i < W; i++) {
      let m = 0; const s = Math.floor(i * step), e = Math.floor((i + 1) * step)
      for (let k = s; k < e; k++) m = Math.max(m, Math.abs(x[k]))
      const h = Math.max(1, m * H * .46); wctx.fillRect(i, H / 2 - h, 1, h * 2)
    }
    wctx.globalAlpha = 1
  }
  if (st.iso !== 'hit') lane(audio.gun, '#1a2224', st.iso === 'all' ? .85 : 1)
  if (st.iso !== 'gun') lane(audio.hit, '#ef522b', .8)
  wctx.fillStyle = '#006f78'
  const marks = [...(a.contacts || []), ...a.shots]
  for (const t of marks) wctx.fillRect(Math.round(t / len * W), 0, 2, 10)
  $('marks').textContent = a.contacts ? 'contactos ' + a.contacts.map(fmt).join(' · ') : a.shots.length ? a.shots.length + (a.shots.length > 1 ? ' tiros a 600 rpm' : ' tiro') : 'gatilho a vazio'
  $('tend').textContent = fmt(len)
  waveCursor = -1
}
let waveCursor = -1, waveSnap = null
function drawCursor(t) {
  const W = wave.width, H = wave.height, x = Math.round(t / ACTIONS[st.action].len * W)
  if (x === waveCursor) return
  if (waveCursor < 0) waveSnap = wctx.getImageData(0, 0, W, H)
  else wctx.putImageData(waveSnap, 0, 0)
  wctx.fillStyle = '#ef522b'; wctx.fillRect(x, 0, 2, H); waveCursor = x
  $('tnow').textContent = fmt(t)
}
wave.addEventListener('pointerdown', e => {
  const r = wave.getBoundingClientRect(), t = (e.clientX - r.left) / r.width * ACTIONS[st.action].len
  if (audio.playing) playFrom(t); else { audio.offset = t }
})

// ---------------------------------------------------------------- cena
const orbit = $('orbit')
const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true, preserveDrawingBuffer: true })
renderer.setPixelRatio(Math.min(devicePixelRatio, 2)); renderer.toneMapping = THREE.ACESFilmicToneMapping; renderer.toneMappingExposure = 1.05
renderer.outputColorSpace = THREE.SRGBColorSpace
orbit.appendChild(renderer.domElement)
const scene = new THREE.Scene()
const camera = new THREE.PerspectiveCamera(28, 1, .01, 50)
{ // ambiente de estúdio para os metais (equivalente simples ao RoomEnvironment)
  const env = new THREE.Scene()
  const room = new THREE.Mesh(new THREE.SphereGeometry(10, 32, 16), new THREE.MeshBasicMaterial({ side: THREE.BackSide, color: 0x8a918c }))
  env.add(room)
  for (const [p, s, c] of [[[0, 8, 0], [10, .2, 10], 3], [[-7, 2, 3], [.2, 4, 6], 2.2], [[7, 3, -2], [.2, 3, 5], 1.4], [[0, -9, 0], [10, .2, 10], .35]]) {
    const m = new THREE.Mesh(new THREE.BoxGeometry(...s), new THREE.MeshBasicMaterial({ color: new THREE.Color(c, c, c) })); m.position.set(...p); env.add(m)
  }
  scene.environment = new THREE.PMREMGenerator(renderer).fromScene(env, .04).texture
}
scene.add(new THREE.HemisphereLight(0xffffff, 0x8a8f86, .6))
const key = new THREE.DirectionalLight(0xffffff, 1.6); key.position.set(1.5, 3, 2.5); scene.add(key)
const rim = new THREE.DirectionalLight(0xdfe8ff, .7); rim.position.set(-2, 1, -2); scene.add(rim)
const blob = (() => { // sombra suave
  const c = document.createElement('canvas'); c.width = c.height = 128; const g = c.getContext('2d')
  const r = g.createRadialGradient(64, 64, 4, 64, 64, 64); r.addColorStop(0, 'rgba(20,30,28,.38)'); r.addColorStop(1, 'rgba(20,30,28,0)')
  g.fillStyle = r; g.fillRect(0, 0, 128, 128)
  const m = new THREE.Mesh(new THREE.PlaneGeometry(1, 1), new THREE.MeshBasicMaterial({ map: new THREE.CanvasTexture(c), transparent: true, depthWrite: false }))
  m.rotation.x = -Math.PI / 2; scene.add(m); return m
})()
const flash = (() => { // clarão na boca do cano
  const c = document.createElement('canvas'); c.width = c.height = 128; const g = c.getContext('2d')
  const r = g.createRadialGradient(64, 64, 2, 64, 64, 60); r.addColorStop(0, 'rgba(255,250,220,1)'); r.addColorStop(.25, 'rgba(255,190,90,.9)'); r.addColorStop(1, 'rgba(255,120,30,0)')
  g.fillStyle = r; g.beginPath()
  for (let i = 0; i < 10; i++) { const a = i / 10 * Math.PI * 2, R = i % 2 ? 26 : 62; g.lineTo(64 + Math.cos(a) * R, 64 + Math.sin(a) * R) }
  g.fill()
  const s = new THREE.Sprite(new THREE.SpriteMaterial({ map: new THREE.CanvasTexture(c), blending: THREE.AdditiveBlending, depthWrite: false, transparent: true }))
  s.scale.set(.12, .12, 1); s.visible = false; return s
})()

const loader = new GLTFLoader()
const models = {}
async function model(o) {
  if (!models[o.file]) models[o.file] = bytes(o.file).then(b => loader.parseAsync(b, ''))
  const gltf = await models[o.file]
  const root = gltf.scene.clone(true)
  const pivot = new THREE.Group(), recoil = new THREE.Group()
  pivot.add(recoil); recoil.add(root)
  if (o.old) root.rotation.y = Math.PI // o GLB antigo tem o cano em −X
  const find = n => { let r = null; root.traverse(x => { if (!r && x.name.replace(/_\d+$/, '') === n) r = x }); return r }
  const parts = { mag: find('KA47_Mag'), handle: find('KA47_ChargingHandle') }
  for (const p of Object.values(parts)) if (p) p.userData.rest = { pos: p.position.clone(), rot: p.rotation.clone() }
  pivot.updateMatrixWorld(true)
  const box = new THREE.Box3().setFromObject(root)
  const muzzle = o.old ? new THREE.Vector3(box.max.x, (box.min.y + box.max.y) / 2 + .02, 0) : new THREE.Vector3(.6089, .0612, 0)
  return { pivot, recoil, root, parts, box, muzzle, o }
}

let cur = null, yaw = -.55, pitch = .16, zoom = 1, spinning = true, view = 'spin'
const target = new THREE.Vector3()
function frame(m) {
  const c = m.box.getCenter(new THREE.Vector3()), size = m.box.getSize(new THREE.Vector3())
  target.copy(c); m.radius = Math.max(size.x, size.y * 2) * .5
  blob.position.set(c.x, m.box.min.y - .04, c.z); blob.scale.set(size.x * 1.15, size.x * .45, 1)
}
function place() {
  const r = cur.radius / Math.tan(THREE.MathUtils.degToRad(camera.fov / 2)) * 1.35 / zoom
  camera.position.set(target.x + r * Math.cos(pitch) * Math.sin(yaw), target.y + r * Math.sin(pitch), target.z + r * Math.cos(pitch) * Math.cos(yaw))
  camera.lookAt(target)
}
function resize() {
  const w = orbit.clientWidth, h = orbit.clientHeight
  renderer.setSize(w, h, false); camera.aspect = w / h; camera.updateProjectionMatrix()
}
new ResizeObserver(resize).observe(orbit)

// ---------------------------------------------------------------- animação das ações (função pura do tempo)
const ease = x => x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x)
const lerp = (a, b, t) => a + (b - a) * t
function pose(t) {
  const a = ACTIONS[st.action], P = { back: 0, rise: 0, handle: 0, flash: false, roll: 0, mag: null }
  for (const s of a.shots) { // recuo e ciclo da alavanca (7,6 cm em 60 ms)
    const d = t - s
    if (d >= 0 && d < .16) {
      const k = d < .02 ? d / .02 : Math.exp(-(d - .02) * 28)
      P.back = Math.max(P.back, k * .014); P.rise = Math.max(P.rise, k * THREE.MathUtils.degToRad(a.id === 'rajada' ? 1.6 : 2.6))
      P.handle = Math.max(P.handle, d < .03 ? d / .03 : Math.max(0, 1 - (d - .03) / .03))
      if (d < .035) P.flash = true
    }
  }
  if (a.id === 'rajada') P.rise += ease((t - .06) / 1) * THREE.MathUtils.degToRad(2.2) * (t < 1.06 ? 1 : Math.max(0, 1 - (t - 1.06) / .3))
  if (a.id === 'vazio') { const d = t - .06; if (d > 0 && d < .08) P.back = .002 * (1 - d / .08) }
  if (a.id === 'recarga') { // inclina a arma e troca o carregador: sai aos 0,292 s, encaixa aos 0,958 s por basculamento
    P.roll = THREE.MathUtils.degToRad(18) * (ease(t / .2) - ease((t - 1.15) / .3))
    const [out, seat] = a.contacts
    if (t < out) P.mag = { y: -.004 * ease((t - .2) / .09), x: 0, tilt: 0, vis: 1 }
    else if (t < .55) { const k = (t - out) / (.55 - out); P.mag = { y: -.004 - .3 * k * k, x: .02 * k, tilt: THREE.MathUtils.degToRad(10) * k, vis: 1 } }
    else if (t < seat) {
      const k = ease((t - .55) / (seat - .55)), y = lerp(-.26, 0, k), tilt = y < -.04 ? THREE.MathUtils.degToRad(13) : THREE.MathUtils.degToRad(13) * (-y / .04)
      P.mag = { y, x: 0, tilt, vis: 1 }
    } else { const d = t - seat; P.mag = { y: .0015 * Math.exp(-d * 30) * Math.sin(d * 90), x: 0, tilt: 0, vis: 1 } }
  }
  return P
}
function animate(m, t) {
  const P = pose(t), o = m.o
  m.recoil.position.x = -P.back; m.recoil.rotation.z = P.rise; m.recoil.rotation.x = P.roll
  const { mag, handle } = m.parts
  if (handle) { const r = handle.userData.rest; handle.position.copy(r.pos); handle.position.x -= .076 * P.handle + (o.exploded ? .06 : 0); if (o.exploded) handle.position.z += .04 }
  if (mag) {
    const r = mag.userData.rest; mag.position.copy(r.pos); mag.rotation.copy(r.rot); mag.visible = true
    if (o.exploded) mag.position.y -= .12
    if (P.mag) { mag.position.y += P.mag.y; mag.position.x += P.mag.x; mag.rotation.z += P.mag.tilt; mag.visible = P.mag.vis > 0 }
  }
  flash.visible = P.flash
  if (P.flash) { flash.position.copy(m.muzzle).add(new THREE.Vector3(.04, 0, 0)); flash.material.rotation = Math.random() * 6.28; const s = .09 + Math.random() * .06; flash.scale.set(s, s, 1) }
}

// ---------------------------------------------------------------- interface
function chips(el, list, active, onPick, extra = () => '') {
  el.innerHTML = ''
  for (const it of list) {
    const b = document.createElement('button'); b.dataset.id = it.id
    b.innerHTML = it.name + (it.key ? ' <kbd>' + it.key + '</kbd>' : '') + extra(it)
    if (it.ref) b.classList.add('ref'); if (it.d) b.classList.add('derived')
    b.classList.toggle('on', it.id === active); b.onclick = () => onPick(it.id); el.appendChild(b)
  }
}
function refreshPanel() {
  const a = ACTIONS[st.action]
  chips($('actions'), ACTIONS, a.id, id => setAction(ACTIONS.findIndex(x => x.id === id)))
  const props = PROPS.map(p => ({ ...p, name: a.id === 'recarga' ? RELOAD_NAMES[p.id] : p.name }))
  chips($('props'), props, st.prop, setProp)
  const noOld = a.id === 'vazio'; $('props').querySelector('[data-id=anterior]').disabled = noOld
  if (noOld) $('props').querySelector('[data-id=anterior]').title = 'A KA-47 anterior não tem som de vazio'
  const p = PROPS.find(p => p.id === st.prop), key = gunKey(a, st.prop)
  $('propnote').innerHTML = a.id === 'recarga'
    ? '<b>Recarga:</b> seleção do Direto 06. Aprovado o <b>Direto 06</b>; as outras ficam só para comparar.'
    : p.note.replace(/<\/?b>/g, m => m) + (key ? '' : ' <b>Sem som de vazio na KA-47 anterior.</b>')
  chips($('takes'), TAKES, st.take, setTake)
  const usesTake = (a.id === 'disparo' || a.id === 'rajada') && st.prop !== 'anterior'
  $('takes').querySelectorAll('button').forEach(b => b.disabled = !usesTake)
  $('takenote').textContent = usesTake ? TAKES.find(t => t.id === st.take).note : 'As tomadas aplicam-se só ao disparo e ao automático das cinco propostas.'
  chips($('contacts'), CONTACTS, st.contact, setContact)
  chips($('isolate'), ISOLATE, st.iso, setIso)
  const c = CONTACTS.find(c => c.id === st.contact)
  $('contactnote').innerHTML = !a.shots.length ? 'Esta ação não dispara: ouve-se só a arma.'
    : c.id === 'ar' ? 'No ar ouve-se só o movimento: sem impacto.'
      : (c.d ? '<b>Derivado</b> por filtros a partir do banco aprovado (Estalo/Polpa), para comparar. ' : 'Banco aprovado (Estalo; Cabeça e Corpo: Polpa). ') + 'Impacto 90 ms depois de cada tiro, variações alternadas.'
  $('levelnote').textContent = st.level && key ? 'Igualação: ' + (gunGainDb(key) >= 0 ? '+' : '') + gunGainDb(key).toFixed(1).replace('.', ',') + ' dB na arma (alvo ' + TARGETS[key.split('-')[0]] + ' dB nas janelas mais fortes, teto de −1 dBFS).' : 'Sem igualação: níveis dos ficheiros.'
  $('loop').classList.toggle('on', st.loop); $('seq').classList.toggle('on', st.seq)
  $('mute').checked = st.mute; $('level').checked = st.level
}
function setAction(i, autoplay = true) { st.action = i; refreshPanel(); hash(); autoplay ? restart() : rebuild().then(() => { audio.offset = 0 }) }
function setProp(id) { if (id === 'anterior' && ACTIONS[st.action].id === 'vazio') return; st.prop = id; refreshPanel(); restart() }
function setTake(id) { st.take = id; refreshPanel(); restart() }
function setContact(id) { st.contact = id; refreshPanel(); restart() }
function setIso(id) { st.iso = id; refreshPanel(); drawWave(); if (audio.playing) playFrom(now()) }

const views = { spin: $('spin'), side: $('side'), top: $('top') }
function setView(v) {
  view = v; Object.entries(views).forEach(([k, b]) => b.classList.toggle('on', k === v))
  if (v === 'side') { yaw = 0; pitch = 0; setSpin(false) }
  if (v === 'top') { yaw = 0; pitch = 1.5; setSpin(false) }
  if (v === 'spin') { pitch = .16; setSpin(true) }
}
function setSpin(on) { spinning = on; $('play').classList.toggle('on', on); icon($('play'), on ? 'pause' : 'play') }
function setZoom(z) { zoom = Math.max(.5, Math.min(3, z)); $('scale').textContent = Math.round(zoom * 100) + '%' }

let loading = 0
async function setObject(i) {
  st.obj = (i + OBJECTS.length) % OBJECTS.length
  const o = OBJECTS[st.obj], ticket = ++loading
  $('number').textContent = String(st.obj + 1).padStart(2, '0') + ' / ' + String(OBJECTS.length).padStart(2, '0') + ' · ' + o.tag
  $('name').textContent = o.name; $('finish').textContent = o.finish; $('source').textContent = o.source
  document.querySelectorAll('.item').forEach(b => b.classList.toggle('on', b.dataset.id === o.id))
  const m = await model(o)
  if (ticket !== loading) return
  if (cur) scene.remove(cur.pivot)
  cur = m; scene.add(m.pivot); m.recoil.add(flash); frame(m); hash()
}
function hash() { const h = '#' + OBJECTS[st.obj].id + (st.action ? '/' + ACTIONS[st.action].id : ''); if (location.hash !== h) history.replaceState(null, '', h) }
function readHash() {
  const [o, a] = location.hash.slice(1).split('/')
  const oi = OBJECTS.findIndex(x => x.id === o), ai = ACTIONS.findIndex(x => x.id === a)
  return { oi: oi < 0 ? 0 : oi, ai: ai < 0 ? 0 : ai }
}

// arrasto, roda e teclas
let drag = null
orbit.addEventListener('pointerdown', e => { drag = { x: e.clientX, y: e.clientY, yaw, pitch }; orbit.setPointerCapture(e.pointerId); setSpin(false); setView('none') })
orbit.addEventListener('pointermove', e => { if (!drag) return; yaw = drag.yaw - (e.clientX - drag.x) * .008; pitch = Math.max(-1.2, Math.min(1.5, drag.pitch + (e.clientY - drag.y) * .006)) })
orbit.addEventListener('pointerup', () => drag = null)
orbit.addEventListener('wheel', e => { e.preventDefault(); setZoom(zoom * (e.deltaY < 0 ? 1.1 : 1 / 1.1)) }, { passive: false })
$('spin').onclick = () => setView('spin'); $('side').onclick = () => setView('side'); $('top').onclick = () => setView('top')
$('play').onclick = () => setSpin(!spinning)
$('minus').onclick = () => setZoom(zoom / 1.2); $('plus').onclick = () => setZoom(zoom * 1.2); $('scale').onclick = () => setZoom(1)
const toggleFull = () => { document.body.classList.toggle('full'); icon($('full'), document.body.classList.contains('full') ? 'exit' : 'full') }
$('full').onclick = toggleFull
$('prev').onclick = () => setObject(st.obj - 1); $('next').onclick = () => setObject(st.obj + 1)
$('go').onclick = () => audio.playing ? pause() : (audio.offset >= ACTIONS[st.action].len - .001 ? playFrom(0) : playFrom(audio.offset))
$('again').onclick = () => playFrom(0)
$('loop').onclick = () => { st.loop = !st.loop; refreshPanel() }
$('seq').onclick = () => { st.seq = !st.seq; refreshPanel(); if (st.seq && !audio.playing) playFrom(0) }
$('speed').onchange = e => { st.speed = +e.target.value; if (audio.playing) playFrom(now()) }
$('vol').oninput = e => { st.vol = +e.target.value; applyVolume() }
$('mute').onchange = e => { st.mute = e.target.checked; applyVolume() }
$('level').onchange = e => { st.level = e.target.checked; refreshPanel(); restart() }
$('one').onclick = () => showCollection(false); $('all').onclick = () => showCollection(true)
function showCollection(on) {
  $('one').classList.toggle('on', !on); $('all').classList.toggle('on', on)
  document.querySelector('.body').hidden = on; $('rail').hidden = on; $('collection').hidden = !on
  if (!on) resize()
}
addEventListener('keydown', e => {
  if (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT' || e.ctrlKey || e.metaKey || e.altKey) return
  const k = e.key.toUpperCase()
  const a = ACTIONS.find(x => x.key === k), p = PROPS.find(x => x.key === k), t = TAKES.find(x => x.key === k)
  if (a) setAction(ACTIONS.indexOf(a))
  else if (p) setProp(p.id)
  else if (t) { if (!$('takes').querySelector('button').disabled) setTake(t.id) }
  else if (k === 'Z' || k === 'X') { const i = CONTACTS.findIndex(c => c.id === st.contact); setContact(CONTACTS[(i + (k === 'X' ? 1 : -1) + CONTACTS.length) % CONTACTS.length].id) }
  else if (e.key === 'Enter') $('go').click()
  else if (e.key === 'Backspace') playFrom(0)
  else if (k === 'L') $('loop').click()
  else if (k === 'S') $('seq').click()
  else if (k === 'M') { st.mute = !st.mute; applyVolume(); refreshPanel() }
  else if (k === 'N') { st.level = !st.level; refreshPanel(); restart() }
  else if (e.key === ' ') setSpin(!spinning)
  else if (k === 'F') toggleFull()
  else if (e.key === 'ArrowLeft') setObject(st.obj - 1)
  else if (e.key === 'ArrowRight') setObject(st.obj + 1)
  else return
  e.preventDefault()
})

// miniaturas (renderizadas aqui, com a mesma luz)
async function thumbs() {
  const r = new THREE.WebGLRenderer({ antialias: true, alpha: true, preserveDrawingBuffer: true })
  r.setSize(480, 220, false); r.toneMapping = renderer.toneMapping; r.outputColorSpace = THREE.SRGBColorSpace
  const cam = new THREE.PerspectiveCamera(24, 480 / 220, .01, 50), out = {}
  for (const o of OBJECTS) {
    const m = await model(o); animate(m, 0); scene.add(m.pivot); const old = cur?.pivot.visible
    if (cur) cur.pivot.visible = false; blob.visible = false
    const c = m.box.getCenter(new THREE.Vector3()), d = m.box.getSize(new THREE.Vector3()).x * 1.9
    cam.position.set(c.x + d * .25, c.y + d * .12, c.z + d); cam.lookAt(c)
    r.render(scene, cam); out[o.id] = r.domElement.toDataURL()
    scene.remove(m.pivot); if (cur) cur.pivot.visible = old; blob.visible = true
  }
  r.dispose(); return out
}
function buildRails(img) {
  $('rail').innerHTML = ''; $('grid').innerHTML = ''
  OBJECTS.forEach((o, i) => {
    const b = document.createElement('button'); b.className = 'item'; b.dataset.id = o.id
    b.innerHTML = '<img alt="" src="' + img[o.id] + '"><span>' + o.name + '<small>' + o.tag + '</small></span>'
    b.onclick = () => setObject(i); $('rail').appendChild(b)
    const g = b.cloneNode(true); g.insertAdjacentHTML('beforeend', '<p>' + o.finish + '</p>')
    g.onclick = () => { showCollection(false); setObject(i) }; $('grid').appendChild(g)
  })
  document.querySelectorAll('.item').forEach(b => b.classList.toggle('on', b.dataset.id === OBJECTS[st.obj].id))
}

// ---------------------------------------------------------------- arranque
const clock = new THREE.Clock()
function loop() {
  const dt = clock.getDelta()
  if (cur) {
    if (spinning) yaw += dt * .45
    tick(); const t = now(); animate(cur, t); drawCursor(t); place()
    renderer.render(scene, camera)
  }
  requestAnimationFrame(loop)
}
const fail = e => { document.body.dataset.estado = 'erro'; $('hint').innerHTML = '<span style="color:#a33b14">Falhou a carregar: ' + String(e?.message || e).slice(0, 140) + '</span>'; console.error(e) }
addEventListener('error', e => fail(e.error || e.message)); addEventListener('unhandledrejection', e => fail(e.reason))
;(async () => {
  document.body.dataset.estado = 'a carregar'
  const h = readHash(); st.action = h.ai
  await setObject(h.oi); resize(); loop()
  document.body.dataset.estado = 'modelo'
  const queue = [...files] // seis de cada vez: servidores locais simples recusam rajadas de ligações
  await Promise.all(Array.from({ length: 6 }, async () => { for (let f; (f = queue.shift());) await load(...f) }))
  refreshPanel(); applyVolume(); await rebuild()
  document.body.dataset.estado = 'audio'
  buildRails(await thumbs())
  window.ka47Preview = { st, audio, events, ready: true }
  document.body.dataset.estado = 'pronta'
})()
addEventListener('hashchange', () => { const h = readHash(); if (h.oi !== st.obj) setObject(h.oi); if (h.ai !== st.action) setAction(h.ai) })
