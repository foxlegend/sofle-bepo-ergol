// Trois jeux de frappe : météores, rythme, lucioles.
// Tout est dessiné sur un canvas et tous les sons sont synthétisés (Web Audio).
{
const B = window.BE, D = B.D, $ = i => document.getElementById(i);
const calme = matchMedia('(prefers-reduced-motion:reduce)');
const cv = $('gcv'), c = cv.getContext('2d'), gi = $('gin'), scene = $('scene');
const MONO = '"Red Hat Mono",ui-monospace,monospace', TITRE = '"Red Hat Display",system-ui,sans-serif';
const borne = (x, a, b) => Math.max(a, Math.min(b, x)), au = a => a[Math.random() * a.length | 0], alea = (a, b) => a + Math.random() * (b - a);
let L = 800, H = 500, dpr = 1;

// ---------------------------------------------------------------- réglages
const R = {j: 'meteores', dis: null, niv: {}, lang: 'mix', all: 0, mus: 60, fx: 80, cal: 0, emu: false, jour: '', duree: 0};
try { Object.assign(R, JSON.parse(localStorage.getItem('bepo-ergol-jeux')) || {}); } catch {}
const garder = () => { try { localStorage.setItem('bepo-ergol-jeux', JSON.stringify(R)); } catch {} };
const JETONS = ['()', '[]', '{}', '=>', '!==', '===', '&&', '||', '<=', '>=', '+=', 'f(x)', 'a[i]', '${x}', 'x++', 'i--', '//', '#id', '@app', 'a.b', '"ok"', "'a'", '`x`', 'a|b', 'a&b', '!ok', 'k:1', 'x;', '50%', '~/bin', '<p>', '</p>', '[0]', '{a}', '(a,b)', 'x=1', 'a_b', '1+1', '3*4', '8/2', '2^3', 'x?1:0', '[...a]', '\\n', '<T>', '->', '::', '{};'];
const niveaux = v => [...(v === 'ergol' ? B.L.ergol.filter(l => l.x).map(l => ({n: l.n === 'Repos' ? 'Touches de repos' : 'Jusqu’à ' + l.n, a: l.a, x: l.x})) : []), {n: 'Toutes les lettres', a: B.abc}, {n: 'Signes du code', code: true}];
const niveau = () => { const n = niveaux(R.dis); return n[borne(R.niv[R.dis] ?? 0, 0, n.length - 1)]; };

// ---------------------------------------------------------------- sons
const A = {ctx: null, ok: false};
const hz = m => 440 * 2 ** ((m - 69) / 12);
const ACC = [[45, 52, 59, 60, 64], [41, 48, 55, 57, 64], [48, 55, 59, 62, 64], [43, 50, 57, 59, 62]]; // la mineur 9, fa maj 9, do maj 9, sol 9
const GAM = [0, 2, 4, 7, 9]; // do pentatonique : tout s'accorde
const penta = n => 60 + 12 * Math.floor(n / 5) + GAM[((n % 5) + 5) % 5];
async function allumer() {
  try {
    if (!A.ctx) {
      const x = A.ctx = new (window.AudioContext || window.webkitAudioContext)({latencyHint: 'interactive'});
      const lim = x.createDynamicsCompressor(); lim.threshold.value = -14; lim.ratio.value = 6; lim.connect(x.destination);
      A.mus = x.createGain(); A.pompe = x.createGain(); A.fx = x.createGain(); A.pompe.connect(A.mus); A.mus.connect(lim); A.fx.connect(lim);
      const n = x.sampleRate * 2.6 | 0, ir = x.createBuffer(2, n, x.sampleRate);
      for (let k = 0; k < 2; k++) { const d = ir.getChannelData(k); for (let i = 0; i < n; i++) d[i] = (Math.random() * 2 - 1) * (1 - i / n) ** 3.2; }
      const cv = x.createConvolver(); cv.buffer = ir;
      A.salleM = x.createGain(); A.salleF = x.createGain(); A.salleM.gain.value = .5; A.salleF.gain.value = .5;
      const rm = x.createConvolver(); rm.buffer = ir; A.salleM.connect(rm); rm.connect(A.mus); A.salleF.connect(cv); cv.connect(A.fx);
      const br = A.bruit = x.createBuffer(1, x.sampleRate * 1.5, x.sampleRate), d = br.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1;
      volumes();
    }
    await Promise.race([A.ctx.resume(), new Promise(r => setTimeout(r, 500))]);
    A.ok = A.ctx.state === 'running';
  } catch { A.ok = false; }
}
function volumes() { if (!A.ctx) return; const t = A.ctx.currentTime; A.mus.gain.setTargetAtTime((R.mus / 100) ** 1.6 * .8, t, .03); A.fx.gain.setTargetAtTime((R.fx / 100) ** 1.6, t, .03); }
function env(t, att, dur, vol, dest, salle) {
  const g = A.ctx.createGain(); g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(vol, t + att); g.gain.exponentialRampToValueAtTime(.0001, t + dur); g.connect(dest);
  if (salle) { const s = A.ctx.createGain(); s.gain.value = salle; g.connect(s); s.connect(dest === A.fx ? A.salleF : A.salleM); }
  return g;
}
function note(type, f, t, dur, vol, o = {}) {
  if (!A.ok) return; const x = A.ctx, os = x.createOscillator(), fl = x.createBiquadFilter(), dest = o.dest || A.fx;
  os.type = type; os.frequency.setValueAtTime(f, t); if (o.f2) os.frequency.exponentialRampToValueAtTime(o.f2, t + (o.gl || dur)); if (o.det) os.detune.value = o.det;
  fl.type = 'lowpass'; fl.Q.value = o.q || .7; fl.frequency.setValueAtTime(o.cut || 9000, t); if (o.cut2) fl.frequency.exponentialRampToValueAtTime(o.cut2, t + dur);
  os.connect(fl); fl.connect(env(t, o.att || .004, dur, vol, dest, o.salle)); os.start(t); os.stop(t + dur + .05);
}
function souffle(t, dur, vol, o = {}) {
  if (!A.ok) return; const s = A.ctx.createBufferSource(), fl = A.ctx.createBiquadFilter(); s.buffer = A.bruit; s.loop = true;
  fl.type = o.type || 'lowpass'; fl.Q.value = o.q || .7; fl.frequency.setValueAtTime(o.f || 2000, t); if (o.f2) fl.frequency.exponentialRampToValueAtTime(o.f2, t + dur);
  s.connect(fl); fl.connect(env(t, o.att || .002, dur, vol, o.dest || A.fx, o.salle)); s.start(t, Math.random()); s.stop(t + dur + .05);
}
const T = () => A.ctx ? A.ctx.currentTime : 0;
const S = {
  // chaque lettre juste monte dans la gamme : un mot tapé fait un petit arpège
  tir(n) { const t = T(), m = penta(5 + n); note('triangle', hz(m), t, .22, .2, {salle: .5}); note('sine', hz(m + 12), t, .1, .06); souffle(t, .05, .09, {type: 'highpass', f: 4200}); note('sawtooth', hz(m + 24), t, .09, .035, {f2: hz(m), cut: 5200}); },
  boum(g = 1) { const t = T(); souffle(t, .75 * g, .5 * Math.min(1.2, g), {f: 2600, f2: 90, salle: .7}); note('sine', 150, t, .55 * g, .6, {f2: 34, gl: .3}); souffle(t + .02, .5, .1, {type: 'highpass', f: 5200, salle: 1}); [0, 1, 2].forEach(i => note('triangle', hz(penta(7 + i * 2)), t + i * .045, .5, .07, {salle: 1})); },
  rate() { const t = T(); note('sine', 130, t, .16, .22, {f2: 78}); souffle(t, .07, .1, {f: 420}); },
  impact() { const t = T(); note('sawtooth', 210, t, .9, .22, {f2: 42, cut: 900, cut2: 90, salle: .6}); souffle(t, 1.1, .42, {f: 900, f2: 60, salle: .5}); },
  glace() { const t = T();[12, 14, 16, 19, 21].forEach((n, i) => note('sine', hz(penta(n)), t + i * .05, 1.1, .08, {salle: 1.2})); souffle(t, .9, .07, {type: 'bandpass', f: 7000, f2: 2500, q: 3, salle: 1}); },
  or() { const t = T();[5, 7, 9, 10, 12, 14, 17].forEach((n, i) => note('triangle', hz(penta(n)), t + i * .055, .8, .12, {salle: .9})); },
  palier() { const t = T();[5, 7, 10, 12].forEach((n, i) => { note('triangle', hz(penta(n)), t + i * .09, .7, .14, {salle: .8}); note('sine', hz(penta(n) + 12), t + i * .09, .4, .05, {salle: .8}); }); },
  carillon(n) { const t = T(), m = penta(5 + n % 13); note('sine', hz(m), t, 1.3, .2, {salle: 1}); note('sine', hz(m) * 2.76, t, .35, .045, {salle: 1}); note('triangle', hz(m + 12), t, .4, .05, {salle: 1}); },
  fin() { const t = T();[45, 52, 60, 64, 71].forEach((m, i) => note('sawtooth', hz(m), t + i * .06, 3.2, .055, {att: .3, cut: 1300, cut2: 260, salle: 1})); },
  joue(m, f) { const t = T(); note('triangle', hz(m), t, .5, .24 * f, {salle: .7}); note('sawtooth', hz(m), t, .28, .07 * f, {cut: 3800, cut2: 600, salle: .5}); note('sine', hz(m + 12), t, .2, .06 * f, {salle: .7}); },
  compte(h) { note('sine', hz(h ? 84 : 72), T(), .14, .16, {salle: .5}); }
};
// ----- Musique : quatre couches qui s'ajoutent avec la réussite
const M = {pas: 0, prochain: 0, bpm: 84, force: 0, timer: 0};
function pas(s, t) {
  const m = M.pas0 ? M.pas0(s) : M.force, q = s % 16, ac = ACC[(s >> 4) % 4], dest = A.pompe, dp = 60 / M.bpm / 4;
  if (q === 0) { for (const n of ac.slice(1)) { note('sawtooth', hz(n), t, dp * 17, .024, {att: .35, cut: 500 + m * 260, cut2: 420, dest, det: -6, salle: .7}); note('sawtooth', hz(n), t, dp * 17, .024, {att: .35, cut: 500 + m * 260, cut2: 420, dest, det: 7}); } }
  if (q === 0 || q === 6 || q === 10) note('sine', hz(ac[0] - (ac[0] > 46 ? 12 : 0)), t, dp * (q ? 3.4 : 5.5), .26, {dest: A.pompe, att: .012});
  if (m >= 1 && (q === 0 || q === 8 || (m >= 3 && q === 11))) { note('sine', 128, t, .24, .5, {f2: 43, gl: .09, dest: A.mus}); souffle(t, .012, .12, {type: 'highpass', f: 3000, dest: A.mus}); A.pompe.gain.cancelScheduledValues(t); A.pompe.gain.setValueAtTime(.45, t); A.pompe.gain.linearRampToValueAtTime(1, t + dp * 3.2); }
  if (m >= 1 && q % 2 === 0) souffle(t + (q % 4 === 2 ? dp * .16 : 0), q % 4 === 2 ? .05 : .025, q % 4 === 2 ? .07 : .035, {type: 'highpass', f: 7800, dest: A.mus});
  if (m >= 2 && (q === 4 || q === 12)) souffle(t, .16, .16, {type: 'bandpass', f: 1900, q: .9, dest: A.mus, salle: .5});
  if (m >= 2 && [0, 3, 6, 9, 12, 14].includes(q)) note('triangle', hz(ac[1 + (q * 5 + (s >> 4)) % 4] + 12), t, .26, .06, {dest: A.pompe, salle: .8});
  if (m >= 3 && q % 4 === 2) note('sine', hz(ac[1 + (s >> 2) % 4] + 24), t, .4, .035, {dest: A.pompe, salle: 1});
}
function musique(bpm, dep) {
  silence(); M.bpm = bpm; M.pas = 0; M.pas0 = null; M.prochain = dep ?? T() + .08; if (!A.ok) return;
  M.timer = setInterval(() => { if (A.ctx.state !== 'running') return; if (M.prochain < T() - .5) M.prochain = T(); while (M.prochain < T() + .14) { pas(M.pas++, M.prochain); M.prochain += 60 / M.bpm / 4; } }, 25);
}
const silence = () => clearInterval(M.timer);

// ---------------------------------------------------------------- décor
const petit = document.createElement('canvas'), pc = petit.getContext('2d'), fond = document.createElement('canvas');
const lueurs = {}, lueur = coul => lueurs[coul] ||= (() => { const k = document.createElement('canvas'); k.width = k.height = 64; const x = k.getContext('2d'), g = x.createRadialGradient(32, 32, 0, 32, 32, 32); g.addColorStop(0, `rgba(${coul},1)`); g.addColorStop(.25, `rgba(${coul},.5)`); g.addColorStop(1, `rgba(${coul},0)`); x.fillStyle = g; x.fillRect(0, 0, 64, 64); return k; })();
const halo = (x, y, r, coul, a = 1) => { c.globalAlpha = a; c.globalCompositeOperation = 'lighter'; c.drawImage(lueur(coul), x - r, y - r, 2 * r, 2 * r); c.globalCompositeOperation = 'source-over'; c.globalAlpha = 1; };
const rideau = (coul, a) => { const k = document.createElement('canvas'); k.width = 1; k.height = 64; const x = k.getContext('2d'), g = x.createLinearGradient(0, 0, 0, 64); g.addColorStop(0, `rgba(${coul},0)`); g.addColorStop(.72, `rgba(${coul},${a})`); g.addColorStop(.9, `rgba(${coul},${a * .8})`); g.addColorStop(1, `rgba(${coul},0)`); x.fillStyle = g; x.fillRect(0, 0, 1, 64); return k; };
const RID = [rideau('230,91,184', .5), rideau('60,120,230', .45), rideau('47,226,166', .8)];
const etoiles = Array.from({length: 150}, () => [Math.random(), Math.random() ** 1.3 * .75, Math.random() * 1.3 + .4, Math.random() * 6]);
let elan = 0; // l'aurore réagit au jeu
function sapin(x, X, Y, h, col) { x.fillStyle = col; for (let k = 0; k < 3; k++) { const y = Y - h * (.28 + k * .24), w = h * (.27 - k * .065); x.beginPath(); x.moveTo(X, y - h * .28); x.lineTo(X + w, y + h * .1); x.lineTo(X - w, y + h * .1); x.fill(); } x.fillRect(X - h * .025, Y - h * .2, h * .05, h * .2); }
function peindreFond() {
  fond.width = L * dpr; fond.height = H * dpr; const x = fond.getContext('2d'); x.scale(dpr, dpr); x.clearRect(0, 0, L, H);
  const monts = (col, y, pts) => { x.fillStyle = col; x.beginPath(); x.moveTo(0, H); pts.forEach((p, i) => x.lineTo(L * i / (pts.length - 1), H * (y - p))); x.lineTo(L, H); x.fill(); };
  if (R.j === 'lucioles') {
    monts('#0d3a33', .74, [.02, .1, .05, .13, .06, .14, .04, .09, .03]); for (let i = 0; i < 26; i++) sapin(x, L * (i + .5) / 26 + (i * 37 % 17) - 8, H * .82, H * (.2 + (i * 53 % 10) / 70), '#0b2f29');
    monts('#08241f', .84, [.02, .03, .01, .02, .03, .01]); for (const [a, h] of [[.03, .62], [.1, .44], [.9, .48], [.975, .66]]) sapin(x, L * a, H * 1.02, H * h, '#051915');
    return;
  }
  monts('#11434d', .8, [.06, .2, .1, .27, .15, .3, .12, .22, .08, .24, .1]); monts('#0b3038', .86, [.12, .05, .16, .08, .12, .04, .1, .17, .06, .13, .05]);
  for (let i = 0; i < 18; i++) sapin(x, L * ((i * 61 % 97) / 97), H * .88, H * (.07 + (i * 29 % 7) / 160), '#082329');
  const g = x.createLinearGradient(0, H * .86, 0, H); g.addColorStop(0, '#0d3d44'); g.addColorStop(1, '#051a1f'); x.fillStyle = g; x.fillRect(0, H * .87, L, H * .13);
  if (R.j !== 'meteores') return;
  // le chalet
  const X = L / 2, Y = H * .885, u = Math.min(L, H * 1.6) / 40; x.fillStyle = '#061b20'; x.beginPath(); x.ellipse(X, Y + u * .7, u * 7, u * 1.3, 0, 0, 7); x.fill();
  x.fillStyle = '#3a2528'; x.fillRect(X - u * 2, Y - u * 2, u * 4, u * 2.3); x.fillStyle = '#2a1a1f'; x.fillRect(X + u * .4, Y - u * 2, u * 1.6, u * 2.3);
  x.fillStyle = '#d5f3ee'; x.beginPath(); x.moveTo(X - u * 2.7, Y - u * 1.8); x.lineTo(X, Y - u * 3.9); x.lineTo(X + u * 2.7, Y - u * 1.8); x.lineTo(X + u * 2.2, Y - u * 1.65); x.lineTo(X, Y - u * 3.3); x.lineTo(X - u * 2.2, Y - u * 1.65); x.fill();
  x.fillStyle = '#ffd27a'; x.fillRect(X - u * 1.3, Y - u * 1.35, u * .95, u * .85); x.fillRect(X + u * .75, Y - u * 1.35, u * .8, u * .85); x.fillStyle = '#3a2528'; x.fillRect(X - u * .87, Y - u * 1.35, u * .1, u * .85);
  sapin(x, X - u * 4.6, Y + u * .4, u * 4.6, '#06191d'); sapin(x, X + u * 4.4, Y + u * .4, u * 3.8, '#06191d');
}
function ciel(t) {
  const g = c.createLinearGradient(0, 0, 0, H); const f = R.j === 'lucioles'; g.addColorStop(0, f ? '#062020' : '#04141f'); g.addColorStop(.65, f ? '#0f4037' : '#0c3a49'); g.addColorStop(1, '#0a2a30'); c.fillStyle = g; c.fillRect(0, 0, L, H);
  c.fillStyle = '#e8fff8'; for (const e of etoiles) { c.globalAlpha = .35 + .4 * Math.abs(Math.sin(t * .6 + e[3])); c.fillRect(e[0] * L, e[1] * H, e[2], e[2]); } c.globalAlpha = 1;
  const w = petit.width = 128, h = petit.height = 72, tt = calme.matches ? 3 : t; pc.globalCompositeOperation = 'lighter';
  RID.forEach((r, k) => { for (let x = 0; x < w; x++) { const v = Math.sin(x * .045 + tt * (.22 + k * .07) + k * 2) + .5 * Math.sin(x * .11 - tt * .31 + k), pli = .55 + .45 * Math.sin(x * .33 + tt * .9 + k * 3 + v * 2); const bas = h * (.42 + k * .05) + v * 8, ht = 26 + 13 * Math.sin(x * .07 + tt * .27 + k) + elan * 12; pc.globalAlpha = borne(pli * (f ? .22 : .42 + elan * .4), 0, 1); pc.drawImage(r, x, bas - ht, 1, ht); } });
  c.globalCompositeOperation = 'lighter'; c.imageSmoothingEnabled = true; c.drawImage(petit, 0, 0, L, H); c.globalCompositeOperation = 'source-over';
  c.fillStyle = '#f4fff6'; const mx = L * .86, my = H * .16, mr = Math.min(L, H) * .038; halo(mx, my, mr * 4, '210,255,240', .35); c.beginPath(); c.arc(mx, my, mr, 0, 7); c.fill();
  c.drawImage(fond, 0, 0, L, H);
}
// ----- Particules
let parts = [], ondes = [], bulles = [], secousse = 0;
function gerbe(x, y, n, col, v = 240, tl = .8) { if (calme.matches) n = n / 4 | 0; for (let i = 0; i < n && parts.length < 480; i++) { const a = Math.random() * 6.3, s = v * (.2 + Math.random()); parts.push({x, y, vx: Math.cos(a) * s, vy: Math.sin(a) * s, l: tl * alea(.5, 1.2), m: tl, col, r: alea(2, 6)}); } }
const bulle = (x, y, s, col = '#fff', px = 22) => bulles.push({x, y, s, col, l: 1, px});
function animer(dt) {
  for (const p of parts) { p.l -= dt; p.x += p.vx * dt; p.y += p.vy * dt; p.vx *= 1 - 1.6 * dt; p.vy = p.vy * (1 - 1.6 * dt) + (p.g ?? 120) * dt; } parts = parts.filter(p => p.l > 0);
  for (const o of ondes) { o.l -= dt * 1.8; } ondes = ondes.filter(o => o.l > 0);
  for (const b of bulles) { b.l -= dt * 1.1; b.y -= 34 * dt; } bulles = bulles.filter(b => b.l > 0);
  secousse = Math.max(0, secousse - dt * 2.4); elan += (borne((G.combo || 0) / 30, 0, 1) - elan) * dt * 1.5;
}
function etincelles() {
  c.globalCompositeOperation = 'lighter'; for (const p of parts) { const a = borne(p.l / p.m, 0, 1), r = p.r * (1 + a) * 1.6; c.globalAlpha = a; c.drawImage(lueur(p.col), p.x - r, p.y - r, 2 * r, 2 * r); }
  for (const o of ondes) { c.globalAlpha = o.l * .8; c.strokeStyle = `rgb(${o.col})`; c.lineWidth = 1 + 7 * o.l; c.beginPath(); c.arc(o.x, o.y, o.r * (1 - o.l ** 2.4), 0, 7); c.stroke(); }
  c.globalCompositeOperation = 'source-over'; c.textAlign = 'center'; c.textBaseline = 'middle'; for (const b of bulles) { c.globalAlpha = Math.min(1, b.l * 1.8); c.font = `900 ${b.px}px ${TITRE}`; c.fillStyle = b.col; c.fillText(b.s, b.x, b.y); } c.globalAlpha = 1;
}
function pilule(x, y, w, h, r = h / 2) { c.beginPath(); c.roundRect(x, y, w, h, r); }

// ---------------------------------------------------------------- parties
let G = {etat: 'menu'}, visible = false;
const mult = () => 1 + Math.min(7, Math.floor(G.combo / 5));
const compter = (att, ch, bon) => { G.n++; if (bon) { G.ok++; return; } G.ko++; if (att) { G.e[att] = (G.e[att] || 0) + 1; if (R.dis === 'ergol' && ch === B.bepoDit(att)) { G.refl++; return true; } } };
const casser = () => { G.combo = 0; M.force = Math.max(0, M.force - 1); };
const monter = (k = 1) => { G.combo += k; G.max = Math.max(G.max, G.combo); if (G.combo % 5 === 0) { M.force = Math.min(3, Math.floor(G.combo / 5)); } };
function mots(min = 2, max = 9, filtre) {
  const n = niveau(); if (n.code && !filtre) return {m: JETONS, p: []};
  const l = {a: n.a || B.abc}; let m = B.listeMots(l, R.lang).filter(w => w.length >= min && w.length <= max && (!filtre || filtre(w))); if (m.length < 14) m = B.listeMots(l, 'mix').filter(w => w.length >= min && w.length <= max && (!filtre || filtre(w)));
  const f = [...new Set([...(n.x || ''), ...B.faibles(R.dis)])]; return {m, p: m.filter(w => f.some(x => w.includes(x)))};
}
const pioche = V => V.p.length > 5 && Math.random() < .5 ? au(V.p) : au(V.m);

// ----- 1. Météores
const COUL = {roc: '255,157,92', glace: '95,230,255', or: '255,214,90', chef: '255,110,190'};
const meteores = {
  debut() { G.vies = 5; G.vague = 0; G.mpm = [11, 21, 36][R.all]; G.V = mots(); G.L = []; G.tirs = []; G.cible = null; G.lent = 0; G.reste = 0; G.att = 0; G.repit = 0; G.touche = 0; musique(84); this.vagueSuivante(); },
  vagueSuivante() { G.vague++; if (G.vague > 1) { S.palier(); G.mpm *= 1.08; } G.reste = 8 + G.vague * 2; G.chef = G.vague % 3 === 0; G.repit = G.vague === 1 ? 1.8 : 3.4; G.annonce = G.vague === 1 ? 'Vague 1' : `Vague ${G.vague}. Relâchez les épaules.`; G.att = 0; },
  sol: () => H * .84,
  naitre() {
    const pris = new Set(G.L.map(m => m.w[0])); let w = pioche(G.V), type = 'roc'; for (let i = 0; i < 25 && (pris.has(w[0]) || G.L.some(m => m.w === w)); i++) w = pioche(G.V);
    if (G.chef && G.reste === 1) { type = 'chef'; const k = [w]; while (k.length < 3) k.push(pioche(G.V)); w = k.join(' '); } else if (G.vague > 1 || G.ok > 40) { const r = Math.random(); type = r < .05 ? 'or' : r < .12 ? 'glace' : 'roc'; }
    const cps = G.mpm * 5 / 60, dur = borne(w.length / cps * (type === 'chef' ? 2.4 : 4.6) + 4, 7, 30), larg = Math.max(60, w.length * 13 + 30); let best = 0, bx = L / 2;
    for (let i = 0; i < 12; i++) { const x = alea(larg / 2 + 10, L - larg / 2 - 10), d = Math.min(...G.L.filter(m => m.y < H * .45).map(m => Math.abs(m.x - x) - (m.larg + larg) / 2), 999); if (i === 0 || d > best) { best = d; bx = x; } }
    G.L.push({w, i: 0, x: bx, y: -40, vy: (this.sol() + 40) / dur, larg, r: type === 'chef' ? 44 : 15 + w.length * 1.6, a: Math.random() * 6, va: alea(-1, 1), type, dx: alea(-14, 14), f: Array.from({length: 9}, () => alea(.8, 1.12))}); G.reste--; G.att = (w.length + 1.6) / cps * .92;
  },
  maj(dt) {
    if (G.repit > 0) { G.repit -= dt; } else { if (G.reste > 0 && (G.att -= dt) <= 0 && G.L.length < 7) this.naitre(); if (G.reste > 0 && !G.L.length && G.att > .5) G.att = .5; if (!G.reste && !G.L.length) this.vagueSuivante(); }
    G.lent = Math.max(0, G.lent - dt); G.touche = Math.max(0, G.touche - dt); const k = G.lent > 0 ? .3 : 1;
    for (const m of G.L) { m.y += m.vy * dt * k; m.x += m.dx * dt * k * .4; m.x = borne(m.x, m.larg / 2, L - m.larg / 2); m.a += m.va * dt; m.choc = Math.max(0, (m.choc || 0) - dt * 6); if (Math.random() < dt * 22 && parts.length < 300) parts.push({x: m.x + alea(-.5, .5) * m.r, y: m.y - m.r * .6, vx: alea(-12, 12), vy: -alea(20, 60), l: .5, m: .5, col: COUL[m.type], r: alea(1, 3), g: -30}); }
    for (const m of G.L.filter(m => m.y >= this.sol())) { G.vies--; G.touche = 1; if (G.cible === m) G.cible = null; casser(); G.mpm *= .93; S.impact(); gerbe(m.x, m.y, 40, '255,140,80', 260); ondes.push({x: m.x, y: m.y, r: 150, l: 1, col: '255,140,80'}); secousse = 1; G.L.splice(G.L.indexOf(m), 1); for (const x of m.w.slice(m.i)) if (/\p{L}/u.test(x)) G.e[x] = (G.e[x] || 0) + .25; }
    if (G.vies <= 0) finir(); for (const t of G.tirs) t.l -= dt * 7; G.tirs = G.tirs.filter(t => t.l > 0);
  },
  touche(ch) {
    if (!G.cible) { if (ch === ' ') return; const m = G.L.filter(m => B.eq(ch, m.w[0]) && m.y > -20).sort((a, b) => b.y - a.y)[0]; if (!m) { const p = [...G.L].sort((a, b) => b.y - a.y)[0]; if (p) { compter(p.w[0], ch); casser(); S.rate(); } return; } G.cible = m; }
    const m = G.cible; if (!B.eq(ch, m.w[m.i])) { if (ch === ' ' && m.i === 0) return; if (compter(m.w[m.i], ch)) bulle(m.x, m.y - m.r - 14, 'réflexe bépo', '#ffc6e6', 18); casser(); m.choc = 1; S.rate(); return; }
    compter(m.w[m.i], ch, true); m.i++; m.y -= m.type === 'chef' ? 1.5 : 3; S.tir(m.i); const [x0, y0] = this.canon(); G.tirs.push({x: x0, y: y0, X: m.x, Y: m.y, l: 1, col: COUL[m.type]}); gerbe(m.x, m.y + m.r * .5, 5, COUL[m.type], 130, .4); if (m.i >= m.w.length) this.detruire(m, true);
  },
  detruire(m, moi) {
    G.L.splice(G.L.indexOf(m), 1); if (G.cible === m) G.cible = null; if (moi) { monter(m.type === 'chef' ? 3 : 1); if (m.y < H * .4) G.mpm = Math.min(110, G.mpm * (m.y < H * .2 ? 1.05 : 1.025)); } const p = m.w.length * 10 * mult() * (m.type === 'chef' ? 2 : 1); G.score += p; bulle(m.x, m.y, '+' + p, '#fff', 20 + Math.min(14, mult() * 2));
    gerbe(m.x, m.y, m.type === 'chef' ? 110 : 44, COUL[m.type], m.type === 'chef' ? 420 : 270); gerbe(m.x, m.y, 14, '255,255,255', 160, .5); ondes.push({x: m.x, y: m.y, r: m.r * 5 + 40, l: 1, col: COUL[m.type]}); secousse = Math.max(secousse, m.type === 'chef' ? .9 : .3); if (moi) S.boum(m.type === 'chef' ? 1.8 : .8 + m.w.length * .04);
    if (moi && m.type === 'glace') { G.lent = 5; S.glace(); bulle(L / 2, H * .3, 'Temps ralenti', '#9ff0ff', 32); } if (moi && m.type === 'or') { S.or(); bulle(L / 2, H * .3, 'Pluie d’étoiles', '#ffe28a', 32);[...G.L].forEach((o, i) => { if (o.type !== 'chef') this.detruire(o); }); }
  },
  canon() { const u = Math.min(L, H * 1.6) / 40; return [L / 2 + u * 1.5, H * .885 - u * 3.6]; },
  dessin() {
    const [x0, y0] = this.canon(), u = Math.min(L, H * 1.6) / 40, X = L / 2, Y = H * .885; halo(X - u * .8, Y - u * .9, u * 2.4, '255,200,110', .35);
    const vise = G.cible || {x: X + 60, y: 0}, an = Math.atan2(vise.y - y0, vise.x - x0); c.save(); c.translate(x0, y0); c.strokeStyle = '#d5f3ee'; c.lineWidth = u * .16; c.beginPath(); c.moveTo(0, 0); c.lineTo(-u * .1, u * 1.2); c.stroke(); c.rotate(an); c.fillStyle = '#d5f3ee'; pilule(-u * .7, -u * .27, u * 1.7, u * .54, u * .15); c.fill(); c.fillStyle = '#ff86cb'; c.fillRect(u * .75, -u * .33, u * .28, u * .66); c.restore();
    if (G.vies > 0) { c.strokeStyle = `rgba(93,240,187,${.12 + .1 * G.vies + G.touche * .3})`; c.lineWidth = 1 + G.vies * .7; c.beginPath(); c.arc(X, Y, u * 7.4, Math.PI, 0); c.stroke(); }
    for (const t of G.tirs) { c.globalCompositeOperation = 'lighter'; c.globalAlpha = t.l; c.strokeStyle = `rgb(${t.col})`; c.lineWidth = 9 * t.l; c.lineCap = 'round'; c.beginPath(); c.moveTo(t.x, t.y); c.lineTo(t.X, t.Y); c.stroke(); c.strokeStyle = '#fff'; c.lineWidth = 2.5; c.stroke(); c.globalAlpha = 1; c.globalCompositeOperation = 'source-over'; }
    for (const m of G.L) {
      const col = COUL[m.type], lg = m.r * 4.2; c.globalCompositeOperation = 'lighter'; const g = c.createLinearGradient(m.x, m.y, m.x - m.dx, m.y - lg); g.addColorStop(0, `rgba(${col},.75)`); g.addColorStop(1, `rgba(${col},0)`); c.fillStyle = g; c.beginPath(); c.moveTo(m.x - m.r * .85, m.y); c.lineTo(m.x - m.dx, m.y - lg); c.lineTo(m.x + m.r * .85, m.y); c.fill(); c.globalCompositeOperation = 'source-over'; halo(m.x, m.y, m.r * 2.3, col, .7);
      c.save(); c.translate(m.x + (m.choc || 0) * 5 * Math.sin(m.choc * 20), m.y); c.rotate(m.a); const roc = (r, f) => { c.fillStyle = f; c.beginPath(); m.f.forEach((k, i) => c.lineTo(Math.cos(i * .698) * r * k, Math.sin(i * .698) * r * k)); c.fill(); }; const pal = {roc: ['#5a3b46', '#93666a'], glace: ['#2b6f8c', '#a6ecff'], or: ['#a86b12', '#ffd75e'], chef: ['#5b1f4c', '#c04c97']}[m.type]; roc(m.r, pal[0]); c.translate(-m.r * .14, -m.r * .14); roc(m.r * .76, pal[1]); c.fillStyle = pal[0]; for (const [a, b, r] of [[-.3, -.15, .17], [.28, .2, .12], [.05, -.42, .1]]) { c.beginPath(); c.arc(a * m.r, b * m.r, r * m.r, 0, 7); c.fill(); } c.restore();
    }
    const px = L < 560 ? 18 : 22; c.font = `600 ${px}px ${MONO}`; c.textBaseline = 'middle'; c.textAlign = 'left'; const cw = c.measureText('m').width;
    for (const m of [...G.L].sort((a, b) => (a === G.cible) - (b === G.cible))) { const w = m.w.length * cw, x = borne(m.x - w / 2, 14, L - w - 14), y = m.y + m.r + 20, act = m === G.cible; c.fillStyle = act ? '#02161bf2' : '#02161bc4'; pilule(x - 11, y - px * .8, w + 22, px * 1.6, 10); c.fill(); if (act) { c.strokeStyle = '#ff86cb'; c.lineWidth = 2.5; c.stroke(); } [...m.w].forEach((k, i) => { if (act && i === m.i) { c.fillStyle = '#ff86cb'; c.fillRect(x + i * cw, y + px * .52, cw, 3); } c.fillStyle = i < m.i ? '#5fae96' : act && i === m.i ? '#ff9fd6' : '#f3fffb'; c.fillText(k === ' ' && act && i === m.i ? '␣' : k, x + i * cw, y); }); }
    if (G.lent > 0) { c.fillStyle = `rgba(120,225,255,${Math.min(.12, G.lent * .1)})`; c.fillRect(0, 0, L, H); }
    if (G.repit > .4) { c.textAlign = 'center'; c.fillStyle = '#fff'; c.globalAlpha = Math.min(1, G.repit); c.font = `900 ${Math.min(44, L / 17)}px ${TITRE}`; c.fillText(G.annonce, L / 2, H * .38); if (G.vague === 1) { c.font = `600 18px ${TITRE}`; c.fillText('La première lettre vise, le mot détruit.', L / 2, H * .38 + 40); } c.globalAlpha = 1; }
    c.textAlign = 'right'; for (let i = 0; i < 5; i++) { c.fillStyle = i < G.vies ? '#5df0bb' : '#ffffff33'; c.beginPath(); const x = L - 26 - i * 24, y = 26; c.moveTo(x - 8, y - 8); c.lineTo(x, y - 11); c.lineTo(x + 8, y - 8); c.quadraticCurveTo(x + 8, y + 5, x, y + 10); c.quadraticCurveTo(x - 8, y + 5, x - 8, y - 8); c.fill(); }
  }
};

// ----- 2. Rythme
const DOIGT = ['255,134,203', '255,200,97', '93,240,187', '124,196,255', '124,196,255', '93,240,187', '255,200,97', '255,134,203'];
const couloir = ch => { const s = D[R.dis].map[ch]; if (!s || s.length > 1 || s[0][1]) return -1; const k = D.keys[s[0][0]]; return k[4] > 3 ? -1 : k[2] ? 7 - k[4] : k[4]; };
const rythme = {
  debut() {
    const bpm = [72, 90, 108][R.all], tps = 60 / bpm; G.bpm = bpm; G.tps = tps; G.N = []; G.M = []; const V = mots(2, 7, w => [...w].every(x => couloir(x) >= 0)); let b = 8, der = '', haut = 7; const FINB = 8 + 4 * 24;
    while (b < FINB - 4) {
      const sec = Math.floor((b - 8) / 32); if (b - 8 === 64) { b += 4; continue; } let w = pioche(V); while (w === der && V.m.length > 1) w = pioche(V); der = w; const dens = R.all === 0 ? (sec > 1 ? .2 : 0) : R.all === 1 ? [.0, .3, .5][sec] ?? .5 : [.35, .6, .8][sec] ?? .8, wi = G.M.length; G.M.push({w, d: b}); let vite = false;
      [...w].forEach((ch, i) => { haut = borne(haut + au([-2, -1, 1, 2]), 4, 13); G.N.push({t: b * tps, ch, k: couloir(ch), m: wi, i, h: haut, e: null}); vite = Number.isInteger(b) ? Math.random() < dens : false; b += vite || !Number.isInteger(b) ? .5 : 1; }); G.M[wi].f = b; b = Math.ceil(b) + (Math.random() < .5 || R.all ? 1 : 2);
    }
    G.duree = (FINB + 2) * tps; G.pads = Array(8).fill(0); G.juge = {p: 0, b: 0, r: 0}; G.avance = [2.6, 2.1, 1.7][R.all]; G.t0 = T() + .15; G.der = -1; musique(bpm, G.t0); M.pas0 = s => { const x = s / 4; return x < 8 ? 0 : x < 24 ? 1 : x < 72 ? 2 : x < 76 ? 0 : x < FINB - 2 ? 3 : 0; };
  },
  horloge: () => A.ok ? T() - G.t0 - (A.ctx.outputLatency || 0) - R.cal / 1000 : G.t,
  maj(dt) {
    const t = this.horloge(); for (let i = 0; i < 8; i++) G.pads[i] = Math.max(0, G.pads[i] - dt * 4); const q = Math.floor(t / G.tps); if (q !== G.der && q >= 4 && q < 8) S.compte(q === 4); G.der = q;
    for (const n of G.N) if (n.e === null && t - n.t > .19) { n.e = 'r'; G.juge.r++; G.n++; G.ko++; G.e[n.ch] = (G.e[n.ch] || 0) + 1; casser(); }
    if (t > G.duree) finir();
  },
  touche(ch) {
    if (ch === ' ') return; const t = this.horloge(), pr = G.N.filter(n => n.e === null && Math.abs(n.t - t) < .24), n = pr.find(n => B.eq(ch, n.ch) && Math.abs(n.t - t) < .19), k = couloir(ch), g = this.geo(); if (k >= 0) G.pads[k] = 1;
    if (!n) { const v = pr[0]; S.rate(); if (v) { if (R.dis === 'ergol' && ch === B.bepoDit(v.ch)) { G.refl++; bulle(g.x(v.k, 1), g.y - 60, 'réflexe bépo', '#ffc6e6', 18); } G.e[v.ch] = (G.e[v.ch] || 0) + .5; } casser(); return; }
    const d = Math.abs(n.t - t), p = d < .075; n.e = p ? 'p' : 'b'; G.juge[n.e]++; G.n++; G.ok++; monter(); G.score += (p ? 100 : 60) * mult(); const x = g.x(n.k, 1); S.joue(penta(n.h), p ? 1 : .7); gerbe(x, g.y, p ? 22 : 10, DOIGT[n.k], 230, .6); ondes.push({x, y: g.y, r: p ? 90 : 55, l: 1, col: DOIGT[n.k]}); bulle(x, g.y - 48, p ? 'Parfait' : n.t > t ? 'Tôt' : 'Tard', p ? '#fff' : '#c9ebe3', p ? 24 : 19);
  },
  geo() { const lw = Math.min(L * .94 / 8, 92), y = H * .74, h0 = H * .08; return {lw, y, h0, x: (k, p) => L / 2 + (k - 3.5 + (k > 3 ? .16 : -.16)) * lw * (.42 + .58 * p), yy: p => h0 + (y - h0) * p}; },
  dessin() {
    const t = this.horloge(), g = this.geo(), bat = calme.matches ? 0 : Math.max(0, 1 - ((t / G.tps) % 1 + 1) % 1 * 2.2);
    for (let k = 0; k < 8; k++) { const col = DOIGT[k], a = .09 + G.pads[k] * .4 + bat * .05, x0 = g.x(k, 0), x1 = g.x(k, 1), w0 = g.lw * .2, w1 = g.lw * .47, gr = c.createLinearGradient(0, g.h0, 0, g.y + 20); gr.addColorStop(0, `rgba(${col},0)`); gr.addColorStop(1, `rgba(${col},${a + .12})`); c.fillStyle = gr; c.beginPath(); c.moveTo(x0 - w0, g.h0); c.lineTo(x0 + w0, g.h0); c.lineTo(x1 + w1, g.y + 26); c.lineTo(x1 - w1, g.y + 26); c.fill(); }
    c.strokeStyle = `rgba(234,255,248,${.5 + bat * .4})`; c.lineWidth = 2 + bat * 2; c.beginPath(); c.moveTo(g.x(0, 1) - g.lw / 2, g.y); c.lineTo(g.x(7, 1) + g.lw / 2, g.y); c.stroke();
    const rep = R.dis === 'ergol' ? 'ASENRTIU' : 'AUIETSRN'; c.textAlign = 'center'; c.textBaseline = 'middle'; for (let k = 0; k < 8; k++) { const x = g.x(k, 1); c.globalAlpha = .35 + G.pads[k] * .65; c.strokeStyle = `rgb(${DOIGT[k]})`; c.lineWidth = 2.5; pilule(x - g.lw * .4, g.y - g.lw * .27, g.lw * .8, g.lw * .54, g.lw * .2); c.stroke(); c.globalAlpha = .55; c.fillStyle = '#eafff8'; c.font = `600 15px ${MONO}`; c.fillText(rep[k], x, g.y + g.lw * .27 + 15); c.globalAlpha = 1; }
    for (let i = G.N.length - 1; i >= 0; i--) { const n = G.N[i], p = 1 - (n.t - t) / G.avance; if (p < 0 || n.e === 'p' || n.e === 'b' || p > 1.22) continue; const pp = p < 1 ? p * p * .45 + p * .55 : p, x = g.x(n.k, pp), y = g.yy(pp), s = .42 + .58 * pp, w = g.lw * .8 * s, h = g.lw * .54 * s; c.globalAlpha = n.e === 'r' ? .25 : Math.min(1, p * 5); halo(x, y, w * .95, DOIGT[n.k], n.e === 'r' ? 0 : .45 * Math.min(1, p * 3)); c.globalAlpha = n.e === 'r' ? .25 : Math.min(1, p * 5); c.fillStyle = `rgb(${DOIGT[n.k]})`; pilule(x - w / 2, y - h / 2, w, h, h * .38); c.fill(); c.fillStyle = '#062128'; c.font = `600 ${h * .74}px ${MONO}`; c.fillText(n.ch.toUpperCase(), x, y + 1); c.globalAlpha = 1; }
    const b = t / G.tps, wi = G.M.findIndex(m => m.f + .3 > b), m = G.M[wi]; if (m) { const px = Math.min(40, L / 14); c.font = `600 ${px}px ${MONO}`; const cw = c.measureText('m').width, x0 = L / 2 - m.w.length * cw / 2 + cw / 2, ns = G.N.filter(n => n.m === wi), y = H * .92; ns.forEach((n, i) => { c.fillStyle = n.e === 'p' || n.e === 'b' ? '#5df0bb' : n.e === 'r' ? '#ff9b9b' : '#fff'; c.fillText(n.ch, x0 + i * cw, y); }); const s = G.M[wi + 1]; if (s) { c.font = `400 ${px * .55}px ${MONO}`; c.fillStyle = '#c9ebe3'; c.textAlign = 'left'; c.fillText(s.w, x0 + m.w.length * cw + 8, y + 3); c.textAlign = 'center'; } }
    if (b >= 4 && b < 8) { c.fillStyle = '#fff'; c.font = `900 90px ${TITRE}`; c.globalAlpha = 1 - b % 1 * .8; c.fillText(8 - Math.floor(b), L / 2, H * .4); c.globalAlpha = 1; } else if (b < 4) { c.fillStyle = '#fff'; c.font = `900 ${Math.min(34, L / 22)}px ${TITRE}`; c.fillText('Tapez la lettre quand elle touche la ligne', L / 2, H * .4); }
    c.fillStyle = '#ffffff22'; c.fillRect(0, H - 4, L, 4); c.fillStyle = '#ff86cb'; c.fillRect(0, H - 4, L * borne(t / G.duree, 0, 1), 4);
  }
};

// ----- 3. Lucioles
const lucioles = {
  debut() {
    const n = niveau(), M_ = D[R.dis].map; let cs = n.code ? [...'()[]{}<>=+-*/&|!?;:_"\'#@$%`~^\\'] : [...new Set(n.a)]; cs = cs.filter(x => M_[x] && M_[x].length === 1); const f = [...new Set([...(n.x || ''), ...B.faibles(R.dis)])].filter(x => cs.includes(x)); G.C = cs; G.F = f; G.reste = 60; G.L = []; G.K = {}; G.att = 1.4; G.libres = []; G.tr = []; G.der = ''; musique(76);
  },
  geo() { const u = Math.min(L * .97 / 15.6, H * .64 / 5.9, 62), x0 = L / 2 - u * 7.55, y0 = H * .97 - u * 5.75; return {u, k: i => { const k = D.keys[i]; return [x0 + (k[0] + (k[2] ? 8.1 : 0)) * u, y0 + k[1] * u, k[3] * u]; }}; },
  maj(dt) {
    G.reste -= dt; if (G.reste <= 0) { finir(); return; } const but = 1 + Math.min(2, Math.floor(G.combo / 8)), vie = [5.5, 3.8, 2.6][R.all] * (1 - .25 * (1 - G.reste / 60)); G.att -= dt;
    if (G.L.length < but && G.att <= 0) { let x, z = 0; do x = G.F.length && Math.random() < .5 ? au(G.F) : au(G.C); while ((x === G.der || G.L.some(l => l.ch === x)) && z++ < 20); G.der = x; const s = D[R.dis].map[x][0]; G.L.push({ch: x, s, t: 0, vie, ox: alea(-80, 80), oy: -alea(120, 240)}); G.att = .28; }
    for (const l of G.L) l.t += dt; for (const l of G.L.filter(l => l.t > l.vie)) { G.L.splice(G.L.indexOf(l), 1); G.n++; G.ko++; G.e[l.ch] = (G.e[l.ch] || 0) + 1; casser(); const [x, y] = this.geo().k(l.s[0]); G.libres.push({x, y, t: 0, perdu: true, a: Math.random() * 6}); }
    for (const k in G.K) if ((G.K[k].t -= dt) <= 0) delete G.K[k]; for (const l of G.libres) { l.t += dt; l.y -= dt * (l.perdu ? 26 : 95) * (l.y > H * .1 ? 1 : 0); l.x += Math.sin(l.t * 2.4 + l.a) * 34 * dt; } G.libres = G.libres.filter(l => !l.perdu || l.t < 2.4).slice(-90);
  },
  touche(ch) {
    if (ch === ' ') return; const g = this.geo(), l = G.L.find(l => B.eq(ch, l.ch));
    if (l) { G.L.splice(G.L.indexOf(l), 1); compter(l.ch, ch, true); monter(); G.tr.push(l.t); const vif = l.t < l.vie * .45, p = Math.round((vif ? 100 : 50) * mult()); G.score += p; const [x, y, h] = g.k(l.s[0]), X = x + g.u / 2, Y = y + h / 2; G.K[l.s[0]] = {t: .5, ok: true, ch: l.ch}; S.carillon(G.combo); gerbe(X, Y, 18, '255,226,122', 150, .8); ondes.push({x: X, y: Y, r: g.u * 1.5, l: 1, col: '255,226,122'}); bulle(X, Y - g.u, vif ? '+' + p + ' vif' : '+' + p, '#ffeeb0', 20); G.libres.push({x: X, y: Y, t: 0, a: Math.random() * 6}); return; }
    const v = G.L[0]; if (!v) return; const rb = compter(v.ch, ch), s = D[R.dis].map[ch]; casser(); S.rate(); v.t = Math.max(v.t, v.vie * .45); if (s && s.length === 1) G.K[s[0][0]] = {t: 1.1, ch}; if (rb) { const [x, y] = g.k(v.s[0]); bulle(x + g.u / 2, y - g.u * .6, 'réflexe bépo', '#ffc6e6', 18); }
  },
  dessin(t) {
    const g = this.geo(), u = g.u; for (const l of G.libres) halo(l.x, l.y, 13 + 5 * Math.sin(t * 3 + l.a), '255,226,122', (l.perdu ? Math.max(0, .5 - l.t * .2) : .55 + .35 * Math.sin(t * 2.2 + l.a * 3)));
    c.textAlign = 'center'; c.textBaseline = 'middle'; const alt = new Set(G.L.flatMap(l => [...(l.s[1] & 2 ? [56] : []), ...(l.s[1] & 1 ? [53] : [])]));
    D.keys.forEach((k, i) => { if (i === 42 || i === 43) return; const [x, y, h] = g.k(i), e = G.K[i], rep = [25, 26, 27, 28, 31, 32, 33, 34].includes(i); c.fillStyle = e ? (e.ok ? '#ffe27a' : '#8c3152') : alt.has(i) ? '#ff86cb' : rep ? '#1c5a4aee' : '#0f3a31e6'; c.strokeStyle = '#7fd3c355'; c.lineWidth = 1.5; pilule(x + 2, y + 2, u - 4, h - 4, u * .16); c.fill(); c.stroke(); if (e || alt.has(i)) { c.fillStyle = e && e.ok ? '#2b2300' : alt.has(i) ? '#33001f' : '#fff'; c.font = `600 ${e ? u * .46 : u * .24}px ${MONO}`; c.fillText(e ? e.ch.toUpperCase() : i === 56 ? 'AltGr' : 'Maj', x + u / 2, y + h / 2 + 1); } if (i === 28 || i === 31) { c.fillStyle = '#eafff8aa'; c.fillRect(x + u * .32, y + h - 9, u * .36, 2.5); } });
    for (const l of G.L) { const [x, y, h] = g.k(l.s[0]), a = borne(1 - l.t * 4, 0, 1) ** 2, X = x + u / 2 + l.ox * a, Y = y + h / 2 + l.oy * a, fin = 1 - l.t / l.vie, b = .8 + .2 * Math.sin(t * 9); halo(X, Y, u * 1.35 * b, '255,226,122', .35 + .65 * Math.min(1, fin * 2)); const ind = borne((l.t / l.vie - .45) * 6, 0, 1); c.fillStyle = '#fff6cf'; c.beginPath(); c.arc(X, Y, u * (.14 + ind * .2), 0, 7); c.fill(); if (ind > 0) { c.globalAlpha = ind; c.fillStyle = '#2b2300'; c.font = `600 ${u * .42}px ${MONO}`; c.fillText(l.ch.toUpperCase(), X, Y + 1); c.globalAlpha = 1; } }
    c.textAlign = 'right'; c.fillStyle = '#fff'; c.font = `900 26px ${TITRE}`; c.fillText(Math.ceil(G.reste) + ' s', L - 18, 28); if (G.reste > 58) { c.textAlign = 'center'; c.font = `900 ${Math.min(30, L / 24)}px ${TITRE}`; c.fillText('Frappez la touche où se pose la luciole', L / 2, H * .2); }
  }
};
const JEU = {meteores, rythme, lucioles};
const TXT = {meteores: ['Météores', 'Des mots tombent sur le chalet. Tapez-les pour les faire exploser.'], rythme: ['Rythme', 'Une mélodie d’une minute environ. Chaque couloir est un doigt.'], lucioles: ['Lucioles', 'Soixante secondes. Une luciole se pose sur une touche : frappez-la sans chercher la lettre.']};

// ---------------------------------------------------------------- déroulement
const cleRec = () => [R.j, R.dis, R.niv[R.dis] ?? 0, R.all].join(':');
function panneau(h) { $('gov').innerHTML = h; $('gov').hidden = !h; $('gpause').disabled = G.etat !== 'jeu' && G.etat !== 'pause'; $('gpause').textContent = G.etat === 'pause' ? 'Reprendre' : 'Pause'; }
function menu() { silence(); G = {etat: 'menu', combo: 0}; parts = []; ondes = []; bulles = []; const r = B.record(cleRec()); panneau(`<h2>${TXT[R.j][0]}</h2><p>${TXT[R.j][1]}</p>${r ? `<p>Votre record : <b>${r.toLocaleString('fr-FR')}</b></p>` : ''}<button class="go" data-a="jouer">Jouer</button><p style="font-size:15px;color:#c9ebe3">Avec le son, c’est mieux. Échap met en pause.</p>`); }
async function jouer() { await allumer(); G = {etat: 'jeu', t: 0, score: 0, combo: 0, max: 0, n: 0, ok: 0, ko: 0, e: {}, refl: 0}; parts = []; ondes = []; bulles = []; M.force = 0; panneau(''); gi.value = ''; gi.focus({preventScroll: true}); JEU[R.j].debut(); }
function pause(v) { if (v && G.etat === 'jeu') { G.etat = 'pause'; A.ctx?.suspend().catch(() => {}); panneau('<h2>Pause</h2><p>Secouez les mains, relâchez les épaules.</p><button class="go" data-a="reprendre">Reprendre</button>'); } else if (!v && G.etat === 'pause') { G.etat = 'jeu'; A.ctx?.resume().catch(() => {}); panneau(''); gi.focus({preventScroll: true}); } }
function finir() {
  if (G.etat !== 'jeu') return; G.etat = 'fin'; silence(); S.fin(); const p = G.n ? 100 * G.ok / G.n : 0, m = R.j === 'lucioles' ? 0 : G.ok / 5 / (G.t / 60), e = {}; for (const k in G.e) if (G.e[k] >= 1) e[k] = Math.round(G.e[k]);
  const rec = B.noter({t: Date.now(), v: R.dis, l: 'jeu ' + R.j, p: +p.toFixed(1), m: +m.toFixed(1), r: G.refl, e}, cleRec(), G.score), rev = Object.entries(e).filter(x => /\S/.test(x[0])).sort((a, b) => b[1] - a[1]).slice(0, 4).map(x => x[0]);
  const auj = new Date().toLocaleDateString('fr-FR'); if (R.jour !== auj) { R.jour = auj; R.duree = 0; } R.duree += G.t; garder(); const moy = G.tr?.length ? G.tr.reduce((a, b) => a + b, 0) / G.tr.length : 0;
  const ligne = [['Précision', p.toFixed(0) + ' %'], R.j === 'rythme' ? ['Parfaits', G.juge.p] : R.j === 'lucioles' ? ['Temps moyen', moy.toFixed(1).replace('.', ',') + ' s'] : ['Vague', G.vague], ['Meilleure série', G.max], ...(R.dis === 'ergol' ? [['Réflexes bépo', G.refl]] : [])];
  if (rec && G.score) S.or(); G.finT = performance.now();
  panneau(`<h2>${rec && G.score ? 'Nouveau record' : R.j === 'meteores' ? 'Le chalet a tenu ' + G.vague + ' vague' + (G.vague > 1 ? 's' : '') : 'Bien joué'}</h2><dl><div><dt>Points</dt><dd>${G.score.toLocaleString('fr-FR')}</dd></div>${ligne.map(l => `<div><dt>${l[0]}</dt><dd>${l[1]}</dd></div>`).join('')}</dl>${rev.length ? `<p>À revoir : <b>${B.esc(rev.join('  '))}</b></p>` : ''}${R.duree > 1200 ? '<p>Plus de 20 minutes de jeu aujourd’hui : vos mains méritent une pause.</p>' : ''}<button class="go" data-a="jouer">Rejouer</button>`);
}
function frappe(ch) { if (G.etat !== 'jeu') return; if (ch === '’') ch = "'"; if (ch === '\u00a0' || ch === '\u202f') ch = ' '; if (G.repit > .4 && ch !== '') return; JEU[R.j].touche(ch); }
const lire = () => { const v = [...gi.value]; gi.value = ''; v.forEach(frappe); };
gi.addEventListener('input', e => { if (!e.isComposing) lire(); }); gi.addEventListener('compositionend', () => setTimeout(lire));
gi.addEventListener('keydown', e => {
  if (e.key === 'Escape') { e.preventDefault(); pause(G.etat === 'jeu'); return; }
  if (e.key === 'Enter') { e.preventDefault(); if (G.etat === 'pause') pause(false); else if (G.etat === 'menu' || (G.etat === 'fin' && performance.now() - G.finT > 900)) jouer(); return; }
  if (e.key === 'Backspace') { e.preventDefault(); if (G.cible) { G.cible.i = 0; G.cible = null; } return; }
  if (R.emu && R.dis === 'ergol') { const x = B.simule(e); if (x !== undefined) { e.preventDefault(); if (x) frappe(x); } }
});
gi.addEventListener('blur', () => setTimeout(() => { if (G.etat === 'jeu' && document.activeElement !== gi) pause(true); }, 120));
document.addEventListener('visibilitychange', () => { if (document.hidden) pause(true); });
$('gov').addEventListener('click', e => { const a = e.target.closest('[data-a]')?.dataset.a; if (a === 'jouer') jouer(); if (a === 'reprendre') pause(false); });
$('gov').addEventListener('keydown', e => { if (e.key === 'Escape' && G.etat === 'pause') pause(false); });
$('gpause').addEventListener('click', () => pause(G.etat === 'jeu'));
$('gplein').addEventListener('click', async () => { try { if (document.fullscreenElement) await document.exitFullscreen(); else await scene.requestFullscreen(); if (G.etat === 'jeu') gi.focus({preventScroll: true}); } catch { $('gplein').textContent = 'Plein écran indisponible ici'; } });
document.querySelector('.gj').addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return; R.j = b.dataset.j; garder(); reglages(); menu(); });
function reglages() {
  if (!R.dis) R.dis = B.vue(); if (R.niv[R.dis] === undefined) { const n = niveaux(R.dis), r = B.rang(R.dis); R.niv[R.dis] = R.dis === 'ergol' ? Math.min(r, n.length - 2) : 0; }
  document.querySelectorAll('.gj button').forEach(b => b.setAttribute('aria-pressed', b.dataset.j === R.j)); $('gdis').value = R.dis; $('gniv').innerHTML = niveaux(R.dis).map((n, i) => `<option value="${i}">${B.esc(n.n)}</option>`).join(''); $('gniv').value = R.niv[R.dis]; $('glang').value = R.lang; $('gall').value = R.all; $('gmus').value = R.mus; $('gfx').value = R.fx; $('gcal').value = R.cal; $('gcalo').textContent = R.cal + ' ms'; $('gemu').checked = R.emu; $('gemuL').hidden = R.dis !== 'ergol'; $('gcalL').hidden = R.j !== 'rythme'; $('glang').hidden = R.j === 'lucioles' || (!!niveau().code && R.j === 'meteores'); peindreFond();
}
for (const [id, f] of [['gdis', v => R.dis = v], ['gniv', v => R.niv[R.dis] = +v], ['glang', v => R.lang = v], ['gall', v => R.all = +v]]) $(id).addEventListener('change', e => { f(e.target.value); garder(); reglages(); menu(); });
$('gemu').addEventListener('change', e => { R.emu = e.target.checked; garder(); });
for (const [id, k] of [['gmus', 'mus'], ['gfx', 'fx'], ['gcal', 'cal']]) $(id).addEventListener('input', e => { R[k] = +e.target.value; $('gcalo').textContent = R.cal + ' ms'; volumes(); garder(); });

// ----- Boucle
function taille() { const r = scene.getBoundingClientRect(); if (!r.width) return; dpr = Math.min(2, devicePixelRatio || 1); if (Math.abs(r.width - L) < 1 && Math.abs(r.height - H) < 1 && cv.width === Math.round(L * dpr)) return; L = r.width; H = r.height; cv.width = Math.round(L * dpr); cv.height = Math.round(H * dpr); peindreFond(); }
const roScene = new ResizeObserver(taille); roScene.observe(scene);
let avant = 0, boucle = 0;
function image(ms) {
  boucle = visible ? requestAnimationFrame(image) : 0; const dt = Math.min(.05, (ms - avant) / 1000 || 0); avant = ms; const t = ms / 1000;
  if (G.etat === 'jeu') { G.t += dt; JEU[R.j].maj(dt); } if (G.etat !== 'pause') animer(dt);
  c.setTransform(dpr, 0, 0, dpr, 0, 0); const k = calme.matches ? 0 : secousse * secousse * 9; c.translate(Math.sin(t * 61) * k, Math.cos(t * 47) * k); ciel(t);
  if (G.etat !== 'menu') { JEU[R.j].dessin(t); etincelles(); c.textBaseline = 'middle'; c.textAlign = 'left'; c.fillStyle = '#fff'; c.font = `900 26px ${TITRE}`; c.fillText(G.score.toLocaleString('fr-FR'), 18, 28); if (G.combo > 1) { c.font = `900 18px ${TITRE}`; c.fillStyle = '#ffc6e6'; c.fillText(`Série ${G.combo}` + (mult() > 1 ? `  ×${mult()}` : ''), 18, 56); } }
}
window.JEUX = {vue(v) { if (v === visible) return; visible = v; if (v) { reglages(); taille(); menu(); avant = performance.now(); if (!boucle) boucle = requestAnimationFrame(image); } else { silence(); G = {etat: 'menu', combo: 0}; A.ctx?.suspend().catch(() => {}); } }};
dispatchEvent(new Event('jeux-pret'));
}
