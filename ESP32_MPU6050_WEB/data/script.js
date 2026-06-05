let scene, camera, renderer, cube;
let targetGyroX = 0, targetGyroY = 0, targetGyroZ = 0;

function parentWidth(elem) {
  return elem.parentElement.clientWidth;
}
function parentHeight(elem) {
  return elem.parentElement.clientHeight;
}

function init3D() {
  scene = new THREE.Scene();
  scene.background = new THREE.Color(0xffffff);

  camera = new THREE.PerspectiveCamera(
    75,
    parentWidth(document.getElementById("3Dcube")) /
    parentHeight(document.getElementById("3Dcube")),
    0.1, 1000
  );

  renderer = new THREE.WebGLRenderer({ antialias: true });
  renderer.setSize(
    parentWidth(document.getElementById("3Dcube")),
    parentHeight(document.getElementById("3Dcube"))
  );
  document.getElementById('3Dcube').appendChild(renderer.domElement);

  const geometry = new THREE.BoxGeometry(5, 1, 4);
  var cubeMaterials = [
    new THREE.MeshBasicMaterial({ color: 0x222222 }), 
    new THREE.MeshBasicMaterial({ color: 0x0a0a0a }), 
    new THREE.MeshBasicMaterial({ color: 0x333333 }), 
    new THREE.MeshBasicMaterial({ color: 0x050505 }), 
    new THREE.MeshBasicMaterial({ color: 0x1a1a1a }), 
    new THREE.MeshBasicMaterial({ color: 0x2b2b2b }), 
  ];
  const material = new THREE.MeshFaceMaterial(cubeMaterials);
  cube = new THREE.Mesh(geometry, material);
  scene.add(cube);
  camera.position.z = 5;
}

function onWindowResize() {
  camera.aspect =
    parentWidth(document.getElementById("3Dcube")) /
    parentHeight(document.getElementById("3Dcube"));
  camera.updateProjectionMatrix();
  renderer.setSize(
    parentWidth(document.getElementById("3Dcube")),
    parentHeight(document.getElementById("3Dcube"))
  );
}
window.addEventListener('resize', onWindowResize, false);

init3D();

// ── Animasi smooth 60fps dengan lerp ─────────────────────
const lerpFactor = 0.25;

function animationLoop() {
  requestAnimationFrame(animationLoop);
  cube.rotation.x += (targetGyroY - cube.rotation.x) * lerpFactor;
  cube.rotation.z += (targetGyroX - cube.rotation.z) * lerpFactor;
  cube.rotation.y += (targetGyroZ - cube.rotation.y) * lerpFactor;
  renderer.render(scene, camera);
}
animationLoop();

// ── WebSocket ke Flask ────────────────────────────────────
let ws;

function connectWebSocket() {
  // Deteksi host otomatis dari URL browser
  const host = window.location.hostname;
  ws = new WebSocket(`ws://${host}:5000/ws-browser`);

  ws.onopen = function () {
    console.log("WebSocket browser terhubung!");
  };

  ws.onmessage = function (event) {
    try {
      const data = JSON.parse(event.data);

      // Update gyroscope
      const gyro = data.gyro;
      targetGyroX = parseFloat(gyro.gyroX);
      targetGyroY = parseFloat(gyro.gyroY);
      targetGyroZ = parseFloat(gyro.gyroZ);

      document.getElementById("gyroX").innerHTML = targetGyroX.toFixed(2);
      document.getElementById("gyroY").innerHTML = targetGyroY.toFixed(2);
      document.getElementById("gyroZ").innerHTML = targetGyroZ.toFixed(2);

      // Update accelerometer
      const acc = data.acc;
      document.getElementById("accX").innerHTML = parseFloat(acc.accX).toFixed(2);
      document.getElementById("accY").innerHTML = parseFloat(acc.accY).toFixed(2);
      document.getElementById("accZ").innerHTML = parseFloat(acc.accZ).toFixed(2);

      // Update suhu
      document.getElementById("temp").innerHTML = parseFloat(data.temp).toFixed(2);

    } catch (e) {
      console.log("Error parse data:", e);
    }
  };

  ws.onerror = function (e) {
    console.log("WebSocket error:", e);
  };

  // Auto reconnect kalau terputus
  ws.onclose = function () {
    console.log("WebSocket terputus, mencoba reconnect dalam 2 detik...");
    setTimeout(connectWebSocket, 2000);
  };
}

connectWebSocket();

// ── Reset posisi ──────────────────────────────────────────
function resetPosition(element) {
  fetch('/' + element.id)
    .then(() => {
      if (element.id === 'reset') {
        targetGyroX = 0; targetGyroY = 0; targetGyroZ = 0;
      } else if (element.id === 'resetX') {
        targetGyroX = 0;
      } else if (element.id === 'resetY') {
        targetGyroY = 0;
      } else if (element.id === 'resetZ') {
        targetGyroZ = 0;
      }
    })
    .catch(err => console.log("Gagal reset:", err));
}