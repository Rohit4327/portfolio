// Desert Run: a red vintage car crossing the desert in four shots.
// Motion rebuilt frame by frame from a reference clip (cut timing, camera moves, framing, wheel spin, dust, debris).
// Everything is a pure function of time t, so any frame can be rendered on its own and the 8 s sequence loops.
// ?t=3.2 renders a single still at t seconds. ?p={...} overrides camera parameters (calibration).
import * as THREE from './vendor/three.module.min.js';

// ---------- timing ----------
const FPS = 24;
const DURATION = 192 / FPS;                 // 8.0 s
const CUT1 = 49 / FPS, CUT2 = 98 / FPS, CUT3 = 145 / FPS; // hard cuts at 2.042, 4.083, 6.042 s
const SPEED = 15;                           // m/s
const WHEEL_R = 0.37;

const query = new URLSearchParams(location.search);
const FIXED_T = query.has('t') ? parseFloat(query.get('t')) : null;
const REDUCED = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;

// ---------- camera parameters per shot ----------
// car-local coordinates: front of the car is -x, its left side (driver side, camera side) is +z, up is +y
const P = {
  fov: 40,
  s1: { d0: 23.5, d1: 14.7, h: 0.1, ox: -0.25, pitch0: 0.148, pitch1: 0.135, roll: 0 },
  s2: { p0: [-8.2, 1.06, 2.76], p1: [-4.2, 1.2, 0.9], t0: [-1.4, 0.8, 0.05], t1: [-0.6, 1.3, 0.25], ease: 1.3, roll0: -0.12, roll1: 0 },
  // shot 3: low beside the rear-left wheel, falling back to about 65 degrees behind it as the car pulls away
  s3: { p0: [2.31, 0.25, 2.1], p1: [5.88, 0.38, 2.97], t0: [1.45, 0.45, 0.95], t1: [0.5, 0.95, 0.6], ease: 1.0, roll0: 0, roll1: 0, dustSize: 2.2, dustAlpha: 1.6 },
  // shot 4: orbit from the car's left side round to behind it while climbing; a dune crest runs along the car's right
  s4: { R0: 17.5, R1: 23, el0: 0.26, el1: 1.2, az0: 1.35, az1: 0.6, crest: 7.0, roll0: 0, roll1: 0, ease: 0.85 },
};
if (query.has('p')) { try { deepMerge(P, JSON.parse(query.get('p'))); } catch (e) { console.warn('bad ?p', e); } }
function deepMerge(a, b) { for (const k in b) { if (b[k] && typeof b[k] === 'object' && !Array.isArray(b[k])) deepMerge(a[k] ??= {}, b[k]); else a[k] = b[k]; } }

// ---------- helpers ----------
const lerp = (a, b, u) => a + (b - a) * u;
const clamp01 = (u) => Math.min(1, Math.max(0, u));
const smooth = (u) => u * u * (3 - 2 * u);
function mulberry32(a) { return () => { a |= 0; a = (a + 0x6d2b79f5) | 0; let t = Math.imul(a ^ (a >>> 15), 1 | a); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; }
function hash(n, k = 0) { let x = (n * 374761393 + k * 668265263) | 0; x = Math.imul(x ^ (x >>> 13), 1274126177); x ^= x >>> 16; return (x >>> 0) / 4294967296; }

// ---------- renderer ----------
const stage = document.getElementById('stage');
const renderer = new THREE.WebGLRenderer({ antialias: true, powerPreference: 'high-performance' });
renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
stage.appendChild(renderer.domElement);
const scene = new THREE.Scene();
const camera = new THREE.PerspectiveCamera(P.fov, 9 / 16, 0.05, 5000);

// ---------- light: sun from the car's right-rear, so the camera-side flank sits in shade like the reference ----------
scene.add(new THREE.HemisphereLight(0xe4f1ff, 0xd3a05d, 2.1));
const sun = new THREE.DirectionalLight(0xfff1e0, 2.6);
sun.position.set(0.6, 1.0, -0.55);
scene.add(sun);

// ---------- sky ----------
const sky = new THREE.Mesh(new THREE.SphereGeometry(1500, 32, 16), new THREE.ShaderMaterial({
  side: THREE.BackSide, depthWrite: false,
  uniforms: { cTop: { value: new THREE.Color('#79bde0') }, cHor: { value: new THREE.Color('#c3cfd4') } },
  vertexShader: 'varying vec3 vDir; void main(){ vDir = normalize(position); gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0); }',
  fragmentShader: `uniform vec3 cTop; uniform vec3 cHor; varying vec3 vDir;
    void main(){ float h = clamp(vDir.y, 0.0, 1.0); gl_FragColor = vec4(mix(cHor, cTop, pow(smoothstep(0.0, 0.42, h), 0.5)), 1.0);
    #include <colorspace_fragment>
    }`,
}));
sky.renderOrder = -1;
scene.add(sky);

// ---------- sand ----------
function sandTexture() {
  const c = document.createElement('canvas'); c.width = c.height = 512;
  const g = c.getContext('2d');
  g.fillStyle = '#d3a05d'; g.fillRect(0, 0, 512, 512);
  const rnd = mulberry32(7);
  for (let i = 0; i < 80; i++) {
    g.fillStyle = (rnd() < 0.5 ? 'rgba(193,143,82,' : 'rgba(224,176,110,') + (0.25 + rnd() * 0.35).toFixed(2) + ')';
    const w = 40 + rnd() * 220, h = 2 + rnd() * 6, x = rnd() * 512, y = rnd() * 512;
    g.fillRect(x, y, w, h); g.fillRect(x - 512, y, w, h); // wrap horizontally
  }
  const t = new THREE.CanvasTexture(c);
  t.wrapS = t.wrapT = THREE.RepeatWrapping; t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 4;
  return t;
}
const sandTex = sandTexture();
function sandPlane(size, tile) {
  const tex = sandTex.clone(); tex.needsUpdate = true; tex.repeat.set(size / tile, size / tile);
  const m = new THREE.Mesh(new THREE.PlaneGeometry(size, size), new THREE.MeshBasicMaterial({ map: tex }));
  m.rotation.x = -Math.PI / 2;
  return m;
}
const ground = sandPlane(4000, 26);
ground.position.set(-60, 0, 0);
scene.add(ground);
// shot 4: a dune top that ends at a crest running along the car's right side, sky beyond it
const dune = sandPlane(1200, 26);
dune.position.set(-60, 0, -P.s4.crest + 600);
scene.add(dune);

// ---------- car ----------
const M = {
  body: new THREE.MeshLambertMaterial({ color: '#8e1d3b', flatShading: true }),
  bodyHi: new THREE.MeshLambertMaterial({ color: '#b82a3e', flatShading: true }),
  chrome: new THREE.MeshLambertMaterial({ color: '#b9cde0', flatShading: true }),
  grille: new THREE.MeshLambertMaterial({ color: '#8fa5bb', flatShading: true }),
  tire: new THREE.MeshLambertMaterial({ color: '#151315', flatShading: true }),
  hub: new THREE.MeshLambertMaterial({ color: '#b3aeb3', flatShading: true }),
  dark: new THREE.MeshLambertMaterial({ color: '#3a2f35', flatShading: true }),
  lamp: new THREE.MeshBasicMaterial({ color: '#e6edf0' }),
  lampRing: new THREE.MeshLambertMaterial({ color: '#a9cbe8' }),
  tail: new THREE.MeshBasicMaterial({ color: '#f2e6e6' }),
  skin: new THREE.MeshLambertMaterial({ color: '#b98a6c', flatShading: true }),
  black: new THREE.MeshLambertMaterial({ color: '#141214', flatShading: true }),
  shirt: new THREE.MeshLambertMaterial({ color: '#c9c3c0', flatShading: true }),
  stripe: new THREE.MeshLambertMaterial({ color: '#e7b9c2' }),
  green: new THREE.MeshLambertMaterial({ color: '#2a9d63' }),
};
function box(w, h, d, mat) { return new THREE.Mesh(new THREE.BoxGeometry(w, h, d), mat); }
function strut(a, b, w, d, mat) { // a box running from a to b in the xy plane at z = a[2]
  const dx = b[0] - a[0], dy = b[1] - a[1];
  const m = box(w, Math.hypot(dx, dy), d, mat);
  m.position.set((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, a[2]);
  m.rotation.z = -Math.atan2(dx, dy);
  return m;
}
function buildCar() {
  const car = new THREE.Group();
  // lower body: side profile of a 50s sedan with wheel arches, extruded across the width
  const s = new THREE.Shape();
  s.moveTo(-2.12, 0.34); s.lineTo(-2.27, 0.58); s.lineTo(-2.22, 0.86); s.lineTo(-1.55, 0.98); s.lineTo(-0.62, 1.03);
  s.lineTo(1.4, 1.03); s.lineTo(2.12, 0.95); s.lineTo(2.27, 0.62); s.lineTo(2.14, 0.34); s.lineTo(1.82, 0.34);
  s.absarc(1.35, 0.34, 0.47, 0, Math.PI, false); s.lineTo(-0.88, 0.34);
  s.absarc(-1.35, 0.34, 0.47, 0, Math.PI, false); s.lineTo(-2.12, 0.34);
  const bodyGeo = new THREE.ExtrudeGeometry(s, { depth: 1.7, bevelEnabled: true, bevelThickness: 0.05, bevelSize: 0.05, bevelSegments: 1, curveSegments: 10 });
  bodyGeo.translate(0, 0, -0.85);
  car.add(new THREE.Mesh(bodyGeo, [M.body, M.bodyHi]));
  // open cabin: roof on pillars, so the driver shows through
  const roof = box(1.18, 0.07, 1.5, M.bodyHi); roof.position.set(0.36, 1.68, 0); car.add(roof);
  for (const z of [0.72, -0.72]) {
    car.add(strut([-0.62, 1.03, z], [-0.23, 1.66, z], 0.07, 0.07, M.body));        // A pillar
    car.add(strut([1.47, 1.03, z * 0.97], [0.92, 1.66, z * 0.97], 0.34, 0.07, M.body)); // C pillar
    car.add(strut([0.4, 1.03, z * 1.02], [0.4, 1.66, z * 1.02], 0.06, 0.06, M.body));  // B pillar
  }
  // tinted rear glass (the front stays open so the driver reads), like the dark cabin in the reference
  const glass = new THREE.MeshLambertMaterial({ color: '#3b3238', side: THREE.DoubleSide });
  const rearGlass = strut([1.36, 1.03, 0], [0.86, 1.66, 0], 0.02, 1.4, glass); car.add(rearGlass);
  for (const z of [0.7, -0.7]) {
    const side = new THREE.Mesh(new THREE.ShapeGeometry(new THREE.Shape([new THREE.Vector2(0.43, 1.04), new THREE.Vector2(1.3, 1.04), new THREE.Vector2(0.88, 1.64), new THREE.Vector2(0.43, 1.64)])), glass);
    side.position.z = z; car.add(side);
  }
  const dash = box(0.22, 0.13, 1.5, M.dark); dash.position.set(-0.5, 1.09, 0); car.add(dash);
  const seatF = box(0.12, 0.42, 1.4, M.dark); seatF.position.set(0.32, 1.24, 0); car.add(seatF);
  const seatR = box(0.12, 0.42, 1.4, M.dark); seatR.position.set(1.18, 1.24, 0); car.add(seatR);
  // driver (left seat), facing -x: dark jacket, moustache, sunglasses
  const torso = box(0.32, 0.42, 0.44, M.black); torso.position.set(0.12, 1.22, 0.38); car.add(torso);
  const shirt = box(0.02, 0.18, 0.12, M.shirt); shirt.position.set(-0.045, 1.33, 0.38); car.add(shirt);
  const head = new THREE.Mesh(new THREE.IcosahedronGeometry(0.11, 1), M.skin); head.position.set(0.02, 1.52, 0.38); car.add(head);
  const hair = new THREE.Mesh(new THREE.IcosahedronGeometry(0.118, 1), M.black); hair.scale.set(1, 0.55, 1); hair.position.set(0.04, 1.585, 0.38); car.add(hair);
  const shades = box(0.03, 0.045, 0.21, M.black); shades.position.set(-0.092, 1.535, 0.38); car.add(shades);
  const tache = box(0.03, 0.03, 0.13, M.black); tache.position.set(-0.098, 1.473, 0.38); car.add(tache);
  const wheelS = new THREE.Mesh(new THREE.TorusGeometry(0.17, 0.02, 6, 16), M.black); wheelS.position.set(-0.3, 1.25, 0.38); wheelS.rotation.y = Math.PI / 2; wheelS.rotation.x = 0.4; car.add(wheelS);
  // chrome and lamps
  for (const x of [-2.31, 2.31]) { const b = box(0.14, 0.13, 1.95, M.chrome); b.position.set(x, 0.46, 0); car.add(b); }
  const grille = box(0.05, 0.2, 1.0, M.grille); grille.position.set(-2.265, 0.7, 0); car.add(grille);
  for (const z of [0.6, -0.6]) {
    const lamp = new THREE.Mesh(new THREE.CylinderGeometry(0.14, 0.14, 0.07, 14), M.lamp); lamp.rotation.z = Math.PI / 2; lamp.position.set(-2.235, 0.82, z); car.add(lamp);
    const ring = new THREE.Mesh(new THREE.TorusGeometry(0.145, 0.028, 5, 14), M.lampRing); ring.rotation.y = Math.PI / 2; ring.position.set(-2.27, 0.82, z); car.add(ring);
    const acc = box(0.05, 0.12, 0.06, M.green); acc.position.set(-2.2, 0.8, z * 1.33); car.add(acc);
    const tail = box(0.05, 0.12, 0.18, M.tail); tail.position.set(2.255, 0.8, z * 1.03); car.add(tail);
    const stripe = box(2.7, 0.025, 0.006, M.stripe); stripe.position.set(0.2, 0.74, Math.sign(z) * 0.903); car.add(stripe);
  }
  // wheels
  const wheels = [];
  for (const x of [-1.35, 1.35]) for (const z of [0.86, -0.86]) {
    const g = new THREE.Group(); g.position.set(x, WHEEL_R, z);
    const tire = new THREE.Mesh(new THREE.CylinderGeometry(WHEEL_R, WHEEL_R, 0.26, 18), M.tire); tire.rotation.x = Math.PI / 2; g.add(tire);
    const spin = new THREE.Group(); g.add(spin);
    for (const sd of [1, -1]) {
      const hub = new THREE.Mesh(new THREE.CylinderGeometry(0.21, 0.23, 0.05, 14), M.hub); hub.rotation.x = Math.PI / 2; hub.position.z = sd * 0.135; spin.add(hub);
      for (let k = 0; k < 3; k++) { const a = (k * 2 * Math.PI) / 3; const d = box(0.05, 0.12, 0.02, M.black); d.position.set(Math.cos(a) * 0.12, Math.sin(a) * 0.12, sd * 0.165); d.rotation.z = a; spin.add(d); }
      const cap = box(0.07, 0.07, 0.02, M.black); cap.position.z = sd * 0.17; spin.add(cap);
    }
    car.add(g); wheels.push(spin);
  }
  // soft shadow cast toward the car's front-left
  // soft-edged rounded rectangle as an alpha map (computed per pixel: canvas blur filters are not reliable everywhere)
  const sc = document.createElement('canvas'); sc.width = 128; sc.height = 64;
  const sg = sc.getContext('2d'), img = sg.createImageData(128, 64);
  for (let y = 0; y < 64; y++) for (let x = 0; x < 128; x++) {
    const dx = Math.max(0, Math.abs(x - 63.5) - 40), dy = Math.max(0, Math.abs(y - 31.5) - 10);
    const a = 1 - smooth(clamp01((Math.hypot(dx, dy) - 4) / 16));
    const i = (y * 128 + x) * 4; img.data[i] = img.data[i + 1] = img.data[i + 2] = Math.round(a * 255); img.data[i + 3] = 255;
  }
  sg.putImageData(img, 0, 0);
  const shadowTex = new THREE.CanvasTexture(sc);
  const shadow = new THREE.Mesh(new THREE.PlaneGeometry(5.6, 2.9), new THREE.MeshBasicMaterial({ color: '#6c4a5a', alphaMap: shadowTex, transparent: true, opacity: 0.8, depthWrite: false }));
  shadow.rotation.x = -Math.PI / 2; shadow.position.set(-0.35, 0.015, 0.7);
  car.add(shadow);
  return { car, wheels, shadow };
}
const { car, wheels, shadow } = buildCar();
scene.add(car);

// ---------- dust: analytic particles kicked up by the wheels, left behind in world space ----------
const DUST_DT = 1 / 70, DUST_LIFE = 1.7, DUST_MAX = Math.ceil(DUST_LIFE / DUST_DT) + 2;
const dustGeo = new THREE.BufferGeometry();
const dPos = new Float32Array(DUST_MAX * 3), dSize = new Float32Array(DUST_MAX), dAlpha = new Float32Array(DUST_MAX);
dustGeo.setAttribute('position', new THREE.BufferAttribute(dPos, 3));
dustGeo.setAttribute('aSize', new THREE.BufferAttribute(dSize, 1));
dustGeo.setAttribute('aAlpha', new THREE.BufferAttribute(dAlpha, 1));
const dustMat = new THREE.ShaderMaterial({
  transparent: true, depthWrite: false,
  uniforms: { uColor: { value: new THREE.Color('#dcb48a') }, uScale: { value: 600 } },
  vertexShader: `attribute float aSize; attribute float aAlpha; varying float vA; uniform float uScale;
    void main(){ vec4 mv = modelViewMatrix * vec4(position, 1.0); vA = aAlpha * smoothstep(0.8, 2.0, -mv.z); // no puffs right in the lens
      gl_Position = projectionMatrix * mv; gl_PointSize = aSize * uScale / max(0.1, -mv.z); }`,
  fragmentShader: `uniform vec3 uColor; varying float vA;
    void main(){ float r = length(gl_PointCoord - 0.5); if (r > 0.5) discard; gl_FragColor = vec4(uColor, vA * smoothstep(0.5, 0.15, r));
    #include <colorspace_fragment>
    }`,
});
const dust = new THREE.Points(dustGeo, dustMat);
dust.frustumCulled = false;
scene.add(dust);
function updateDust(t, shot) {
  // the wheel close-up (shot 3) is buried in a much thicker cloud than the wide shots
  const big = shot === 3 ? P.s3.dustSize : 1, thick = shot === 3 ? P.s3.dustAlpha : 1;
  const base = Math.floor(t / DUST_DT);
  for (let j = 0; j < DUST_MAX; j++) {
    const n = base - j, te = n * DUST_DT, age = t - te;
    if (age < 0 || age > DUST_LIFE) { dAlpha[j] = 0; continue; }
    const r1 = hash(n, 1), r2 = hash(n, 2), r3 = hash(n, 3), r4 = hash(n, 4);
    const front = n % 5 === 0, side = n % 2 ? 1 : -1;
    const ex = -SPEED * te + (front ? -1.35 : 1.35) + (r1 - 0.5) * 0.4;
    const k = 1.8, f = (1 - Math.exp(-k * age)) / k;
    dPos[j * 3] = ex + (2.5 + r2 * 3.5) * f * (shot === 3 ? 1.3 : 1);             // drifts back behind the car
    dPos[j * 3 + 1] = 0.15 + (0.8 + r3 * 1.6) * f + 0.25 * age;                     // rises and keeps lifting
    dPos[j * 3 + 2] = side * 0.9 + side * (0.2 + r4 * 1.2) * f * (shot === 3 ? 0.3 : 1); // spreads sideways
    dSize[j] = (0.6 + 2.6 * age) * (0.7 + 0.6 * r2) * (front ? 0.6 : 1) * big;
    dAlpha[j] = Math.min(0.95, 0.62 * thick * Math.pow(1 - age / DUST_LIFE, 1.4) * Math.min(1, age / 0.08));
  }
  dustGeo.attributes.position.needsUpdate = dustGeo.attributes.aSize.needsUpdate = dustGeo.attributes.aAlpha.needsUpdate = true;
}

// ---------- debris: red panels peeling off the body in shot 3 ----------
const DEB_DT = 1 / 90, DEB_LIFE = 1.1, DEB_N = Math.ceil(DEB_LIFE / DEB_DT) + 2;
const debris = new THREE.InstancedMesh(new THREE.PlaneGeometry(1, 1), new THREE.MeshBasicMaterial({ side: THREE.DoubleSide }), DEB_N);
debris.frustumCulled = false;
const debColors = ['#c8283f', '#9a1b3c', '#e0414a', '#7c1531', '#b02040'].map((c) => new THREE.Color(c));
for (let i = 0; i < DEB_N; i++) debris.setColorAt(i, debColors[i % 5]);
scene.add(debris);
const _m = new THREE.Matrix4(), _q = new THREE.Quaternion(), _e = new THREE.Euler(), _p = new THREE.Vector3(), _s = new THREE.Vector3();
function updateDebris(t, shot) {
  const base = Math.floor(t / DEB_DT);
  for (let j = 0; j < DEB_N; j++) {
    const n = base - j, te = n * DEB_DT, age = t - te;
    if (shot !== 3 || age < 0 || age > DEB_LIFE || te < CUT2 - 0.5) { _m.makeScale(0, 0, 0); debris.setMatrixAt(j, _m); continue; }
    const r = (k) => hash(n, k + 10);
    // shed from the flank and deck, streaming up and leaning toward the nose like the painted strokes in the reference
    const onTop = r(0) < 0.3;
    const lx = -1.2 + r(1) * 3.3, ly = onTop ? 1.05 : 0.7 + r(2) * 0.45, lz = onTop ? (r(3) - 0.2) * 1.4 : 0.93;
    if (r(14) < 0.3) { _m.makeScale(0, 0, 0); debris.setMatrixAt(j, _m); continue; } // thin the stream out
    const vxRel = -(0.3 + r(4) * 1.8), vy = 2 + r(5) * 3.5, vz = 0.2 + r(6) * 1.3;
    _p.set(-SPEED * te + lx - SPEED * age + vxRel * age, ly + vy * age - 1.5 * age * age, lz + vz * age);
    _e.set(r(7) * 6 + age * (r(8) - 0.5) * 6, r(9) * 6 + age * 3, r(10) * 6 + age * (r(11) - 0.5) * 5);
    _q.setFromEuler(_e);
    const shrink = age > 0.7 * DEB_LIFE ? 1 - (age - 0.7 * DEB_LIFE) / (0.3 * DEB_LIFE) : 1;
    _s.set((0.3 + r(12) * 0.45) * shrink, (0.04 + r(13) * 0.06) * shrink, 1);
    _m.compose(_p, _q, _s);
    debris.setMatrixAt(j, _m);
  }
  debris.instanceMatrix.needsUpdate = true;
}

// ---------- cameras ----------
const UP = new THREE.Vector3(0, 1, 0);
const HEADING = new THREE.Vector3(-1, 0, 0); // the car drives toward -x
const _a = new THREE.Vector3(), _b = new THREE.Vector3(), _u = new THREE.Vector3();
const lerp3 = (out, a, b, u) => out.set(lerp(a[0], b[0], u), lerp(a[1], b[1], u), lerp(a[2], b[2], u));
function look(pos, target, roll, up = UP) { camera.position.copy(pos); camera.up.copy(up); camera.lookAt(target); camera.rotateZ(roll); }
function placeCamera(t, shot) {
  const cx = -SPEED * t;
  if (shot === 1) {
    const s = P.s1, u = t / CUT1;
    camera.position.set(cx + s.ox, s.h, lerp(s.d0, s.d1, u));
    camera.rotation.set(lerp(s.pitch0, s.pitch1, u), 0, s.roll, 'YXZ');
  } else if (shot === 2) {
    const s = P.s2, u = clamp01((t - CUT1) / (CUT2 - CUT1)), e = Math.pow(u, s.ease);
    lerp3(_a, s.p0, s.p1, e).x += cx; lerp3(_b, s.t0, s.t1, e).x += cx;
    look(_a, _b, lerp(s.roll0, s.roll1, e));
  } else if (shot === 3) {
    const s = P.s3, u = clamp01((t - CUT2) / (CUT3 - CUT2)), e = Math.pow(u, s.ease);
    lerp3(_a, s.p0, s.p1, e).x += cx; lerp3(_b, s.t0, s.t1, e).x += cx;
    look(_a, _b, lerp(s.roll0, s.roll1, e));
  } else {
    const s = P.s4, u = clamp01((t - CUT3) / (DURATION - CUT3)), e = Math.pow(u, s.ease);
    const R = lerp(s.R0, s.R1, e), el = lerp(s.el0, s.el1, e), az = lerp(s.az0, s.az1, e);
    _b.set(cx, 0.9, 0);
    _a.set(cx + R * Math.cos(el) * Math.cos(az), 0.9 + R * Math.sin(el), R * Math.cos(el) * Math.sin(az));
    // blend the up vector from world-up to the car's heading so the top-down end frame has the nose pointing up
    _u.copy(UP).lerp(HEADING, smooth(clamp01((el - 0.6) / (Math.PI / 2 - 0.6)))).normalize();
    look(_a, _b, lerp(s.roll0, s.roll1, e), _u);
  }
}

// ---------- frame ----------
function render(t) {
  t = t >= 0 ? t % DURATION : DURATION + (t % DURATION);
  // frame index; the tolerance (2.5 ms) keeps each cut on its frame despite float rounding and rAF tick jitter
  const fi = t * FPS + 0.06;
  const shot = fi < 49 ? 1 : fi < 98 ? 2 : fi < 145 ? 3 : 4;
  car.position.set(-SPEED * t, 0.015 * Math.sin(t * 21) + 0.01 * Math.sin(t * 33 + 1), 0);
  const roll = (SPEED * t) / WHEEL_R;
  for (const w of wheels) w.rotation.z = roll;
  ground.visible = shot !== 4;
  dune.visible = shot === 4;
  updateDust(t, shot);
  updateDebris(t, shot);
  placeCamera(t, shot);
  sky.position.copy(camera.position);
  renderer.render(scene, camera);
}

function resize() {
  const w = stage.clientWidth || 360, h = stage.clientHeight || 640;
  renderer.setSize(w, h, false);
  camera.aspect = w / h;
  camera.fov = P.fov;
  camera.updateProjectionMatrix();
  dustMat.uniforms.uScale.value = (h * renderer.getPixelRatio()) / (2 * Math.tan(THREE.MathUtils.degToRad(P.fov / 2)));
}
window.addEventListener('resize', () => { resize(); if (FIXED_T !== null || REDUCED) render(FIXED_T ?? 1.2); });
resize();

window.__renderAt = render; // for stills while calibrating
const t0 = performance.now();
if (FIXED_T !== null || REDUCED) {
  render(FIXED_T ?? 1.2);
} else {
  const loop = () => { render((performance.now() - t0) / 1000); requestAnimationFrame(loop); };
  render(0); // draw the first frame right away instead of waiting for the first rAF
  requestAnimationFrame(loop);
}
