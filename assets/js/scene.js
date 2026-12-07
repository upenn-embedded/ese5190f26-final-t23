// Desk Music Controller - 3D model that follows the page scroll
// Built with three.js. All parts are simple boxes and cylinders.

import * as THREE from "three";
import { RoomEnvironment } from "three/addons/environments/RoomEnvironment.js";
import { RoundedBoxGeometry } from "three/addons/geometries/RoundedBoxGeometry.js";
import { EffectComposer } from "three/addons/postprocessing/EffectComposer.js";
import { RenderPass } from "three/addons/postprocessing/RenderPass.js";
import { UnrealBloomPass } from "three/addons/postprocessing/UnrealBloomPass.js";
import { OutputPass } from "three/addons/postprocessing/OutputPass.js";

// ---------------- renderer, scene, camera ----------------

const canvas = document.getElementById("bg3d");
const renderer = new THREE.WebGLRenderer({ canvas: canvas, antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
renderer.setSize(window.innerWidth, window.innerHeight);
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;

const scene = new THREE.Scene();
const BG = 0x05070f;
scene.background = new THREE.Color(BG);
scene.fog = new THREE.Fog(BG, 90, 220);

const pmrem = new THREE.PMREMGenerator(renderer);
scene.environment = pmrem.fromScene(new RoomEnvironment(), 0.04).texture;
scene.environmentIntensity = 0.3;

const camera = new THREE.PerspectiveCamera(35, window.innerWidth / window.innerHeight, 0.1, 300);

const composer = new EffectComposer(renderer);
composer.addPass(new RenderPass(scene, camera));
const bloom = new UnrealBloomPass(new THREE.Vector2(window.innerWidth, window.innerHeight), 0.45, 0.4, 0.9);
composer.addPass(bloom);
composer.addPass(new OutputPass());

// ---------------- lights ----------------

scene.add(new THREE.HemisphereLight(0x8fb8ff, 0x101018, 0.6));

const sun = new THREE.DirectionalLight(0xffffff, 1.4);
sun.position.set(18, 30, 20);
sun.castShadow = true;
sun.shadow.mapSize.set(2048, 2048);
sun.shadow.camera.left = -25;
sun.shadow.camera.right = 25;
sun.shadow.camera.top = 25;
sun.shadow.camera.bottom = -25;
sun.shadow.bias = -0.0005;
scene.add(sun);

const rim1 = new THREE.PointLight(0x06b6d4, 120, 60);
rim1.position.set(-20, 12, -15);
scene.add(rim1);

const rim2 = new THREE.PointLight(0x8b5cf6, 120, 60);
rim2.position.set(20, 8, -20);
scene.add(rim2);

// ---------------- floor ----------------

const floor = new THREE.Mesh(
  new THREE.PlaneGeometry(400, 400),
  new THREE.MeshStandardMaterial({ color: 0x0a0e1a, roughness: 0.85, metalness: 0.1 })
);
floor.rotation.x = -Math.PI / 2;
floor.receiveShadow = true;
scene.add(floor);

const grid = new THREE.GridHelper(200, 100, 0x0e7490, 0x1e293b);
grid.material.transparent = true;
grid.material.opacity = 0.35;
grid.position.y = 0.01;
scene.add(grid);

// ---------------- textures made with canvas ----------------

// 3D printer layer lines
function make_layer_texture() {
  const c = document.createElement("canvas");
  c.width = 64;
  c.height = 64;
  const g = c.getContext("2d");
  g.fillStyle = "#808080";
  g.fillRect(0, 0, 64, 64);
  for (let y = 0; y < 64; y += 4) {
    g.fillStyle = "#9a9a9a";
    g.fillRect(0, y, 64, 2);
  }
  const t = new THREE.CanvasTexture(c);
  t.wrapS = THREE.RepeatWrapping;
  t.wrapT = THREE.RepeatWrapping;
  t.repeat.set(4, 30);
  return t;
}

// zig-zag pattern on the Trill Bar
function make_slider_texture() {
  const c = document.createElement("canvas");
  c.width = 128;
  c.height = 512;
  const g = c.getContext("2d");
  g.fillStyle = "#0c0c0f";
  g.fillRect(0, 0, 128, 512);
  g.strokeStyle = "#26262c";
  g.lineWidth = 3;
  for (let y = 0; y < 512; y += 22) {
    g.beginPath();
    for (let x = 0; x <= 128; x += 16) {
      const yy = y + ((x / 16) % 2 == 0 ? 0 : 8);
      if (x == 0) g.moveTo(x, yy);
      else g.lineTo(x, yy);
    }
    g.stroke();
  }
  return new THREE.CanvasTexture(c);
}

// ---------------- materials ----------------

const layer_tex = make_layer_texture();
const pla = new THREE.MeshStandardMaterial({
  color: 0x17181d, roughness: 0.72, metalness: 0.05,
  bumpMap: layer_tex, bumpScale: 0.6
});
const pla_shell = pla.clone();          // tower shell, can fade out
pla_shell.transparent = true;

const acrylic = new THREE.MeshStandardMaterial({
  color: 0x8f96a3, roughness: 0.35, emissive: new THREE.Color(0xff0000), emissiveIntensity: 0
});
const slider_mat = new THREE.MeshStandardMaterial({
  map: make_slider_texture(), roughness: 0.5, metalness: 0.1
});
const pink = new THREE.MeshStandardMaterial({ color: 0xf6b3c6, roughness: 0.55 });
const white = new THREE.MeshStandardMaterial({ color: 0xc9ccd2, roughness: 0.5 });
const dark = new THREE.MeshStandardMaterial({ color: 0x0b0b0e, roughness: 0.4 });
const pcb_mat = new THREE.MeshStandardMaterial({ color: 0x1f63c6, roughness: 0.45, metalness: 0.1 });
const metal = new THREE.MeshStandardMaterial({ color: 0xc8ccd4, roughness: 0.25, metalness: 0.9 });

function box(w, h, d, mat, x, y, z) {
  const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), mat);
  m.position.set(x, y, z);
  m.castShadow = true;
  m.receiveShadow = true;
  return m;
}

// ---------------- the device ----------------
// x = width, y = up, z = toward the user.
// Tower is from z = -11 to 0, slider tray is from z = 0 to 13.

const W = 9;
const device = new THREE.Group();
scene.add(device);

const model = new THREE.Group();     // everything, moved so it is centered
model.position.z = -1;
device.add(model);

// --- tray: bottom slab, rim, acrylic panel, slider ---
const tray_bottom = new THREE.Group();
tray_bottom.add(box(W, 0.4, 13, pla, 0, 0.2, 6.5));
model.add(tray_bottom);

const tray_top = new THREE.Group();
tray_top.add(box(0.5, 0.9, 13, pla, -W / 2 + 0.25, 0.85, 6.5));
tray_top.add(box(0.5, 0.9, 13, pla, W / 2 - 0.25, 0.85, 6.5));
tray_top.add(box(W, 0.9, 0.5, pla, 0, 0.85, 12.75));

const panel = box(W - 1, 0.25, 12, acrylic, 0, 0.75, 6.5);
tray_top.add(panel);

const slider = new THREE.Mesh(new RoundedBoxGeometry(2.6, 0.16, 11, 3, 0.08), slider_mat);
slider.position.set(0, 0.95, 6.5);
slider.castShadow = true;
tray_top.add(slider);
model.add(tray_top);

// light from the backlight panel
const panel_light = new THREE.PointLight(0xff0000, 0, 30, 1.5);
panel_light.position.set(0, 2.5, 6.5);
tray_top.add(panel_light);

// --- piezo sensors under the panel ---
const piezos = new THREE.Group();
for (const z of [3.5, 9.5]) {
  const disc = new THREE.Mesh(new THREE.CylinderGeometry(1.5, 1.5, 0.35, 40), dark);
  disc.position.set(0, 0.6, z);
  disc.castShadow = true;
  piezos.add(disc);
  const ear = box(3.8, 0.1, 0.9, dark, 0, 0.45, z);
  piezos.add(ear);
}
model.add(piezos);

// --- tower shell (side profile pushed across the width) ---
const tower = new THREE.Group();

const profile = new THREE.Shape();
// points are (depth, height); depth goes toward the back
profile.moveTo(0, 0);
profile.lineTo(0, 4);
profile.lineTo(3.2, 8.6);
profile.lineTo(11, 8.6);
profile.lineTo(11, 0);
profile.lineTo(0, 0);

const shell_geo = new THREE.ExtrudeGeometry(profile, {
  depth: W, bevelEnabled: true, bevelSize: 0.15, bevelThickness: 0.15, bevelSegments: 3
});
shell_geo.rotateY(Math.PI / 2);   // depth -> -z, extrude -> +x
shell_geo.translate(-W / 2, 0, 0);
const shell = new THREE.Mesh(shell_geo, pla_shell);
shell.castShadow = true;
shell.receiveShadow = true;
tower.add(shell);

// --- LCD on the sloped face ---
const slope = Math.atan2(3.2, 4.6);
const lcd = new THREE.Group();
lcd.position.set(0, 6.3, -1.6);
lcd.rotation.x = -slope;
lcd.translateZ(0.17);

const lcd_frame = new THREE.Mesh(new THREE.BoxGeometry(5.0, 4.4, 0.12), white);
lcd.add(lcd_frame);

const lcd_canvas = document.createElement("canvas");
lcd_canvas.width = 320;
lcd_canvas.height = 256;
const lcd_tex = new THREE.CanvasTexture(lcd_canvas);
lcd_tex.colorSpace = THREE.SRGBColorSpace;
const screen = new THREE.Mesh(
  new THREE.PlaneGeometry(4.2, 3.36),
  new THREE.MeshBasicMaterial({ map: lcd_tex, toneMapped: false })
);
screen.position.z = 0.07;
lcd.add(screen);
tower.add(lcd);

// --- key on top ---
const key = new THREE.Group();
key.position.set(0, 8.6, -5.2);
key.add(box(1.5, 0.35, 1.5, dark, 0, 0.17, 0));        // switch
const cap = new THREE.Mesh(new THREE.CylinderGeometry(0.95, 1.35, 1.0, 4, 1), pink);
cap.rotation.y = Math.PI / 4;
cap.position.y = 0.85;
cap.castShadow = true;
key.add(cap);
tower.add(key);

model.add(tower);

// --- parts inside the tower ---
const inside = new THREE.Group();

const pcb = new THREE.Group();
pcb.add(box(5.2, 0.16, 7.0, pcb_mat, 0, 0, 0));
pcb.add(box(1.0, 0.25, 1.0, dark, 0.6, 0.2, -0.5));    // MCU
pcb.add(box(0.7, 0.25, 0.7, dark, -1.2, 0.2, 2.0));    // debugger
pcb.add(box(0.8, 0.3, 0.6, metal, 2.0, 0.22, 3.2));    // USB
for (let i = 0; i < 14; i++) {
  pcb.add(box(0.12, 0.5, 0.12, metal, -2.3, 0.3, -3.0 + i * 0.4));
}
pcb.position.set(0, 3.8, -6.5);
pcb.rotation.x = -0.15;
inside.add(pcb);

const breadboard = box(6.2, 0.7, 3.2, white, 0, 0.75, -2.4);
inside.add(breadboard);
for (let i = 0; i < 3; i++) {
  const fet = new THREE.Group();
  fet.add(box(0.9, 1.1, 0.35, dark, 0, 0.55, 0));
  fet.add(box(0.9, 0.9, 0.08, metal, 0, 1.5, -0.13));
  fet.position.set(-1.8 + i * 1.8, 1.1, -2.6);
  inside.add(fet);
}

// jumper wires
const wire_colors = [0xef4444, 0x111111, 0xf97316, 0x8b5cf6, 0x3b82f6, 0x22c55e, 0xfacc15, 0xe5e7eb];
for (let i = 0; i < 16; i++) {
  const a = new THREE.Vector3(-2 + Math.random() * 4, 3.9, -8 + Math.random() * 4);
  const b = new THREE.Vector3(-2.5 + Math.random() * 5, 1.4, -3.5 + Math.random() * 2);
  const mid = a.clone().lerp(b, 0.5).add(new THREE.Vector3((Math.random() - 0.5) * 6, 1.5 + Math.random() * 2, (Math.random() - 0.5) * 3));
  const curve = new THREE.CatmullRomCurve3([a, mid, b]);
  const tube = new THREE.Mesh(
    new THREE.TubeGeometry(curve, 30, 0.06, 6, false),
    new THREE.MeshStandardMaterial({ color: wire_colors[i % wire_colors.length], roughness: 0.5 })
  );
  inside.add(tube);
}
model.add(inside);

device.traverse(function (o) {
  if (o.isMesh) {
    o.castShadow = true;
    o.receiveShadow = true;
  }
});

// ---------------- LCD drawing (same layout as draw_info() in tap_integration.c) ----------------
// Canvas is 2x of the real 160 x 128 screen, so every MCU pixel is s = 2 canvas pixels.

const ON_COLOR = "#ffc800";     // yellow (255, 200, 0)
const OFF_COLOR = "#6e6e6e";    // gray (110, 110, 110)
const TEXT_COLOR = "#ffffff";
const CHAR_W = 8;
const LEFT_X = 4;
const RIGHT_X = 155;

// state: 0 stopped, 1 playing, 2 paused, 3 offline
const songs = [
  { title: "ESE5190 Final Demo", total: 215 },
  { title: "Desk Music Track 2", total: 187 },
  { title: "Desk Music Track 3", total: 242 }
];
let song_index = 0;
const lcd_state = { state: 1, time: 83, volume: 45, tap_on: true };

function lcd_text(g, x, y, str, color) {
  // one char every 8 pixels, like LCD_drawString
  const s = 2;
  g.fillStyle = color;
  for (let i = 0; i < str.length; i++) {
    g.fillText(str[i], (x + i * CHAR_W) * s, y * s - 1);
  }
}

function lcd_block(g, x0, y0, x1, y1, color) {
  const s = 2;
  g.fillStyle = color;
  g.fillRect(x0 * s, y0 * s, (x1 - x0 + 1) * s, (y1 - y0 + 1) * s);
}

function time_text(sec) {
  return Math.floor(sec / 60) + ":" + String(sec % 60).padStart(2, "0");
}

function draw_lcd() {
  const g = lcd_canvas.getContext("2d");
  const song = songs[song_index];
  g.fillStyle = "#000";
  g.fillRect(0, 0, 320, 256);
  g.font = "bold 19px Consolas, monospace";
  g.textBaseline = "top";

  // clock, top left
  const now = new Date();
  const clock_str = String(now.getHours()).padStart(2, "0") + ":" + String(now.getMinutes()).padStart(2, "0");
  lcd_text(g, LEFT_X, 8, clock_str, TEXT_COLOR);

  // state icon + state, top right
  const state_x = RIGHT_X - (6 * CHAR_W + 4);
  const icon_x = state_x - 11;
  if (lcd_state.state == 1) {
    for (let i = 0; i <= 6; i++) {
      lcd_block(g, icon_x + i, 8 + Math.floor(i / 2), icon_x + i, 14 - Math.floor(i / 2), ON_COLOR);
    }
    lcd_text(g, state_x, 8, "PLAYING", ON_COLOR);
  } else if (lcd_state.state == 2) {
    lcd_block(g, icon_x + 1, 8, icon_x + 2, 14, OFF_COLOR);
    lcd_block(g, icon_x + 4, 8, icon_x + 5, 14, OFF_COLOR);
    lcd_text(g, state_x, 8, "PAUSED ", OFF_COLOR);
  } else if (lcd_state.state == 0) {
    lcd_block(g, icon_x + 1, 9, icon_x + 5, 13, OFF_COLOR);
    lcd_text(g, state_x, 8, "STOPPED", OFF_COLOR);
  } else {
    lcd_text(g, state_x, 8, "OFFLINE", OFF_COLOR);
  }

  // two lines
  lcd_block(g, LEFT_X, 23, RIGHT_X, 23, OFF_COLOR);
  lcd_block(g, LEFT_X, 94, RIGHT_X, 94, OFF_COLOR);

  // title, 20 char, centered by the PC
  const title = song.title.slice(0, 20);
  const pad = 20 - title.length;
  const centered = " ".repeat(Math.floor(pad / 2)) + title + " ".repeat(Math.ceil(pad / 2));
  lcd_text(g, 0, 45, centered, TEXT_COLOR);

  // progress bar: played part yellow, the rest gray
  if (lcd_state.time > 0) {
    const bar_x = LEFT_X + Math.floor(lcd_state.time * (RIGHT_X - LEFT_X) / song.total);
    lcd_block(g, LEFT_X, 66, bar_x, 70, ON_COLOR);
    lcd_block(g, bar_x + 1, 66, RIGHT_X, 70, OFF_COLOR);
  } else {
    lcd_block(g, LEFT_X, 66, RIGHT_X, 70, OFF_COLOR);
  }

  // time under the bar
  lcd_text(g, LEFT_X, 77, time_text(lcd_state.time), TEXT_COLOR);
  lcd_text(g, RIGHT_X - (6 * CHAR_W + 4), 77, time_text(song.total).padStart(7, " "), TEXT_COLOR);

  // volume: "VOL" + 10 segments + number
  lcd_text(g, LEFT_X, 105, "VOL", TEXT_COLOR);
  const seg_x0 = LEFT_X + 3 * CHAR_W + 2;
  const lit = Math.floor((lcd_state.volume + 5) / 10);
  for (let i = 0; i < 10; i++) {
    const x = seg_x0 + i * 4;
    lcd_block(g, x, 105, x + 2, 112, i < lit ? ON_COLOR : OFF_COLOR);
  }
  lcd_text(g, seg_x0 + 40 + 4, 105, String(lcd_state.volume), TEXT_COLOR);

  // tap badge, bottom right
  const tap_x0 = RIGHT_X - (6 * CHAR_W + 4) - 2;
  if (lcd_state.tap_on) {
    lcd_block(g, tap_x0, 102, RIGHT_X, 115, ON_COLOR);
    lcd_text(g, tap_x0 + 2, 105, "TAP ON ", "#000000");
  } else {
    lcd_block(g, tap_x0, 102, RIGHT_X, 115, OFF_COLOR);
    lcd_text(g, tap_x0 + 2, 105, "TAP OFF", TEXT_COLOR);
  }

  lcd_tex.needsUpdate = true;
}

// ---------------- tap ripples on the desk ----------------

const ripples = [];
const ripple_geo = new THREE.RingGeometry(0.9, 1.0, 64);
function add_ripple(x, z) {
  const m = new THREE.Mesh(ripple_geo, new THREE.MeshBasicMaterial({
    color: 0x22d3ee, transparent: true, opacity: 1, side: THREE.DoubleSide, toneMapped: false
  }));
  m.rotation.x = -Math.PI / 2;
  m.position.set(x, 0.03, z);
  scene.add(m);
  ripples.push({ mesh: m, age: 0 });
}

// slider touch glow
const touch = new THREE.Mesh(
  new THREE.SphereGeometry(0.45, 24, 16),
  new THREE.MeshBasicMaterial({ color: 0x67e8f9, toneMapped: false })
);
touch.scale.set(1.6, 0.4, 1.6);
touch.visible = false;
tray_top.add(touch);

// ---------------- keyframes for each part of the page ----------------
// cam / look are for a model turned by "rot". shift moves the model left or right on screen.

const KEYS = {
  hero:    { cam: [30, 16, 32], look: [0, 3.5, 0],  shift:  0.20, rot: 0.0,  spin: 1, explode: 0 },
  tap:     { cam: [22, 10, 30], look: [0, 1.5, 6],  shift:  0.22, rot: 0.55, spin: 0, explode: 0 },
  slide:   { cam: [-7, 26, 25], look: [0, 1, 5],    shift: -0.22, rot: 0.0,  spin: 0, explode: 0 },
  button:  { cam: [14, 21, 12], look: [0, 7, -4],   shift:  0.22, rot: 0.3,  spin: 0, explode: 0 },
  lcd:     { cam: [2.5, 12.5, 7.5], look: [0, 6.2, -2], shift: -0.2, rot: 0.0, spin: 0, explode: 0 },
  rgb:     { cam: [-18, 15, 26], look: [0, 1, 5],   shift:  0.22, rot: -0.3, spin: 0, explode: 0 },
  inside:  { cam: [28, 20, 26], look: [0, 5, 0],    shift: -0.2, rot: -0.5, spin: 0, explode: 1 },
  gallery: { cam: [34, 22, 44], look: [0, 3, 0],    shift:  0.0, rot: 0.0,  spin: 1, explode: 0 },
  report:  { cam: [38, 26, 48], look: [0, 3, 0],    shift:  0.0, rot: 0.0,  spin: 1, explode: 0 }
};

const steps = Array.from(document.querySelectorAll("[data-step]"));

// where we are in the story, as a number like 2.4
function story_position() {
  const mid = window.scrollY + window.innerHeight / 2;
  const anchors = steps.map(function (el) {
    const top = el.getBoundingClientRect().top + window.scrollY;
    return top + Math.min(el.offsetHeight, window.innerHeight) / 2;
  });
  if (mid <= anchors[0]) return 0;
  for (let i = 0; i < anchors.length - 1; i++) {
    if (mid < anchors[i + 1]) {
      return i + (mid - anchors[i]) / (anchors[i + 1] - anchors[i]);
    }
  }
  return anchors.length - 1;
}

function smooth(t) {
  t = Math.min(1, Math.max(0, (t - 0.15) / 0.7));   // hold a little at each step
  return t * t * (3 - 2 * t);
}

function mix(a, b, t) { return a + (b - a) * t; }

function nearest_angle(target, current) {
  const two_pi = Math.PI * 2;
  return target + two_pi * Math.round((current - target) / two_pi);
}

// ---------------- mouse parallax ----------------

const mouse = { x: 0, y: 0 };
window.addEventListener("pointermove", function (e) {
  mouse.x = e.clientX / window.innerWidth - 0.5;
  mouse.y = e.clientY / window.innerHeight - 0.5;
});

// ---------------- resize ----------------

let view_w = window.innerWidth;
let view_h = window.innerHeight;
function on_resize() {
  view_w = window.innerWidth;
  view_h = window.innerHeight;
  renderer.setSize(view_w, view_h);
  composer.setSize(view_w, view_h);
  camera.aspect = view_w / view_h;
  camera.updateProjectionMatrix();
}
window.addEventListener("resize", on_resize);

// ---------------- animation loop ----------------

const clock = new THREE.Clock();
const cam_pos = new THREE.Vector3(60, 40, 70);   // start far away, fly in
const cam_look = new THREE.Vector3(0, 3, 0);
let spin_angle = 0;
let shift_now = 0;
let explode_now = 0;
let lcd_timer = 0;
let song_timer = 0;
let tap_count = 0;
let tap_plan = [];
let key_timer = 0;
let slide_i = 0;
let slide_t = 0;
let slide_done = false;
let rgb_plan = [];

// ---------------- RGB backlight, same as color_change() on the MCU ----------------
// rainbow: next / previous song and resume, 120 steps x 20.48 ms = 2.46 s
// blue:    volume change, one short breath, 30 steps = 0.61 s
// red:     pause, fade in 25 steps = 0.51 s, then stays red while paused

const FX_LEN = { rainbow: 2.46, blue: 0.61, red: 0.51 };
const RED = new THREE.Color(0xff0000);
const BLUE = new THREE.Color(0x0000ff);
let fx_mode = "none";
let fx_time = 0;

const rgb_list = [0xff0000, 0xffff00, 0x00ff00, 0x00ffff, 0x0000ff, 0xff00ff, 0xff0000].map(function (c) {
  return new THREE.Color(c);
});
function rgb_at(t) {               // t from 0 to 1
  const f = t * (rgb_list.length - 1);
  const i = Math.min(Math.floor(f), rgb_list.length - 2);
  return rgb_list[i].clone().lerp(rgb_list[i + 1], f - i);
}

// called when the PC sends ACK
function flash_start(mode) {
  fx_mode = mode;
  fx_time = 0;
}

// what the PC does for each command, then it sends ACK
function pc_command(cmd) {
  if (cmd == "PM") { lcd_state.state = 2; flash_start("red"); }
  if (cmd == "RM") { lcd_state.state = 1; flash_start("rainbow"); }
  if (cmd == "NT" || cmd == "PT") {
    const n = songs.length;
    song_index = cmd == "NT" ? (song_index + 1) % n : (song_index + n - 1) % n;
    lcd_state.time = 0;
    lcd_state.state = 1;
    flash_start("rainbow");
  }
  if (cmd[0] == "+" || cmd[0] == "-") {
    // +1 / -1 is 5 %, +2 / -2 is 10 %
    lcd_state.volume = Math.min(100, Math.max(0, lcd_state.volume + 5 * Number(cmd)));
    flash_start("blue");
  }
  draw_lcd();
}

// highlight one row in a story panel, for example data-tap="2"
function mark_row(name, value) {
  const rows = document.querySelectorAll("[data-" + name + "]");
  for (let i = 0; i < rows.length; i++) {
    rows[i].classList.toggle("on", rows[i].getAttribute("data-" + name) == String(value));
  }
}

function animate() {
  const dt = Math.min(clock.getDelta(), 0.05);
  const time = clock.elapsedTime;

  // which keyframes are we between?
  const p = story_position();
  const i0 = Math.floor(p);
  const i1 = Math.min(i0 + 1, steps.length - 1);
  const t = smooth(p - i0);
  const k0 = KEYS[steps[i0].dataset.step];
  const k1 = KEYS[steps[i1].dataset.step];
  const active = (t < 0.5 ? steps[i0] : steps[i1]).dataset.step;

  const small = view_w < 900;
  const far = small ? 1.8 : 1.3;

  const want_pos = new THREE.Vector3(
    mix(k0.cam[0], k1.cam[0], t), mix(k0.cam[1], k1.cam[1], t), mix(k0.cam[2], k1.cam[2], t)
  );
  const want_look = new THREE.Vector3(
    mix(k0.look[0], k1.look[0], t), mix(k0.look[1], k1.look[1], t), mix(k0.look[2], k1.look[2], t)
  );
  want_pos.sub(want_look).multiplyScalar(far).add(want_look);
  want_pos.x += mouse.x * 3;
  want_pos.y -= mouse.y * 2;

  const ease = Math.min(1, dt * 3);
  cam_pos.lerp(want_pos, ease);
  cam_look.lerp(want_look, ease);
  camera.position.copy(cam_pos);
  camera.lookAt(cam_look);

  // move the model left or right on the screen
  const want_shift = small ? 0 : mix(k0.shift, k1.shift, t);
  shift_now += (want_shift - shift_now) * ease;
  camera.setViewOffset(view_w, view_h, -shift_now * view_w, small ? view_h * 0.2 : 0, view_w, view_h);

  // turn the model
  const spin = mix(k0.spin, k1.spin, t);
  if (spin > 0.99) spin_angle += dt * 0.35;
  const rot_fixed = nearest_angle(mix(k0.rot, k1.rot, t), spin_angle);
  const want_rot = mix(rot_fixed, spin_angle, spin);
  device.rotation.y += (want_rot - device.rotation.y) * ease;

  // exploded view
  const want_explode = mix(k0.explode, k1.explode, t);
  explode_now += (want_explode - explode_now) * ease;
  const e = explode_now;
  tower.position.y = e * 7.5;
  tray_top.position.y = e * 3.2;
  piezos.position.y = e * 1.4;
  pla_shell.opacity = 1 - e * 0.8;
  pla_shell.depthWrite = e < 0.05;
  inside.visible = e > 0.02;

  // ----- LCD values move like a real song -----
  song_timer += dt;
  if (song_timer >= 1) {
    song_timer = 0;
    if (lcd_state.state == 1) {
      lcd_state.time++;
      if (lcd_state.time > songs[song_index].total) lcd_state.time = 0;
    }
  }
  lcd_timer += dt;
  if (lcd_timer > 0.1) {
    lcd_timer = 0;
    draw_lcd();
  }

  // ----- tap gesture demo: 1 tap, 2 taps, 3 taps -----
  // tap_plan holds events: { wait, n }. n = 0 is a tap, n > 0 means the gesture is done.
  if (active == "tap" && tap_plan.length == 0) {
    tap_count = tap_count % 3 + 1;
    for (let j = 0; j < tap_count; j++) {
      tap_plan.push({ wait: j == 0 ? 0.5 : 0.3, n: 0 });
    }
    tap_plan.push({ wait: 0.82, n: tap_count });   // 800 ticks with no tap = gesture done
    tap_plan.push({ wait: 2.6, n: -1 });           // wait for the LED before the next demo
  }
  if (tap_plan.length > 0) {
    tap_plan[0].wait -= dt;
    if (tap_plan[0].wait <= 0) {
      const ev = tap_plan.shift();
      if (ev.n == 0) {
        const spot = new THREE.Vector3(2.8, 0, 15.5);
        device.localToWorld(spot);
        add_ripple(spot.x, spot.z);
      } else if (ev.n == 1) {
        mark_row("tap", 1);
        pc_command(lcd_state.state == 1 ? "PM" : "RM");
      } else if (ev.n == 2) {
        mark_row("tap", 2);
        pc_command("NT");
      } else if (ev.n == 3) {
        mark_row("tap", 3);
        pc_command("PT");
      }
    }
  }
  for (let j = ripples.length - 1; j >= 0; j--) {
    const r = ripples[j];
    r.age += dt;
    const s = 1 + r.age * 9;
    r.mesh.scale.set(s, s, s);
    r.mesh.material.opacity = Math.max(0, 1 - r.age / 1.2);
    if (r.age > 1.2) {
      scene.remove(r.mesh);
      r.mesh.material.dispose();
      ripples.splice(j, 1);
    }
  }

  // ----- slider demo: +1, +2, -1, -2 -----
  // The Trill Bar sends one command when the finger is lifted
  touch.visible = false;
  if (active == "slide") {
    const SLIDES = [1, 2, -1, -2];
    const mv = SLIDES[slide_i];
    const go = 0.45 * Math.abs(mv);                 // time to slide
    const len = 3.5 * Math.abs(mv);                 // one slide length on the bar
    const start = mv > 0 ? 10.5 : 2.5;              // toward the screen = louder
    slide_t += dt;
    if (slide_t < go) {
      touch.visible = true;
      touch.position.set(0, 1.1, start - Math.sign(mv) * len * (slide_t / go));
      mark_row("len", Math.abs(mv));
    } else if (!slide_done) {
      slide_done = true;
      const old = lcd_state.volume;
      pc_command((mv > 0 ? "+" : "") + mv);
      const box = document.getElementById("vol-readout");
      if (box) {
        box.textContent = "VOL " + old + " \u2192 " + lcd_state.volume + "   (" + (mv > 0 ? "+" : "") + mv * 5 + "%)";
      }
    }
    if (slide_t > go + 1.4) {
      slide_i = (slide_i + 1) % SLIDES.length;
      slide_t = 0;
      slide_done = false;
    }
  }

  // ----- key press demo -----
  cap.position.y = 0.85;
  if (active == "button") {
    key_timer += dt;
    if (key_timer > 1.6) {
      key_timer = 0;
      lcd_state.tap_on = !lcd_state.tap_on;
    }
    if (key_timer < 0.15) cap.position.y = 0.6;
  } else {
    lcd_state.tap_on = true;
  }

  // ----- RGB demo: next song, volume, pause, resume -----
  if (active == "rgb" && rgb_plan.length == 0) {
    rgb_plan.push({ wait: 0.6, cmd: "NT", row: "rainbow" });
    rgb_plan.push({ wait: 3.0, cmd: "+1", row: "blue" });
    rgb_plan.push({ wait: 1.4, cmd: "PM", row: "red" });
    rgb_plan.push({ wait: 2.6, cmd: "RM", row: "rainbow" });
    rgb_plan.push({ wait: 2.8, cmd: "", row: "" });
  }
  if (rgb_plan.length > 0) {
    rgb_plan[0].wait -= dt;
    if (rgb_plan[0].wait <= 0) {
      const ev = rgb_plan.shift();
      if (ev.cmd != "") pc_command(ev.cmd);
      mark_row("fx", ev.row);
    }
  }

  // ----- RGB backlight -----
  let light = 0;
  let color = RED;
  if (fx_mode != "none") {
    fx_time += dt;
    const f = Math.min(fx_time / FX_LEN[fx_mode], 1);
    // dark -> bright -> dark, red only fades in
    const tri = fx_mode == "red" ? f : (f < 0.5 ? f * 2 : (1 - f) * 2);
    light = tri * tri * 0.94;                // squared, like the MCU
    if (fx_mode == "rainbow") color = rgb_at(f);
    if (fx_mode == "blue") color = BLUE;
    if (f >= 1) fx_mode = "none";
  }
  if (fx_mode == "none" && lcd_state.state == 2) {
    light = 0.93;                            // RED_HOLD while paused
    color = RED;
  }
  acrylic.emissive.copy(color);
  acrylic.emissiveIntensity = light * 0.8;
  panel_light.color.copy(color);
  panel_light.intensity = light * 45;

  composer.render();
  requestAnimationFrame(animate);
}

draw_lcd();
on_resize();
animate();
document.getElementById("loader").classList.add("done");
document.body.classList.add("has-3d");
