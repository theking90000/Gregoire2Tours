import "../styles/style.scss";

import greg from "../assets/img/greg.webp?url";

import {
  onResourceInfoUpdate,
  releaseLock,
  startLoading,
  pushResource,
} from "./load";

const app = document.getElementById("app")!;

function createProgression() {
  const progressionWrapper = document.createElement("div");
  const progression = document.createElement("div");

  progressionWrapper.classList.add("progression-wrapper");
  progressionWrapper.appendChild(progression);
  progression.classList.add("progression");

  app.appendChild(progressionWrapper);

  return progression;
}

const prog = createProgression();

onResourceInfoUpdate((info) => {
  prog.style.width = `${(info.loaded / info.total) * 100}%`;

  if (info.loaded === info.total) {
    loadTitleScreen();
  }
});

startLoading(10);

document.addEventListener("DOMContentLoaded", () => {
  setTimeout(() => {
    releaseLock(); /** ensure we get all loaded */
  }, 100);
});

/** dummy resource */
pushResource(async () => {
  //await new Promise((r) => setTimeout(r, 1000));
});

const gregImg = pushResource(
  () =>
    new Promise<HTMLImageElement>((r) => {
      const img = new Image();
      img.onload = () => r(img);
      img.src = greg;
      return img;
    })
);

function loadTitleScreen() {
  app.innerHTML = `
    <div class="home" id="home" style="z-index: 100">
        <h1>Grégoire de Tour (2 tours)</h1>
        <button onclick="startGame()">Lancer le jeu</button>
        <small class="credits">
          Modèle « boeing 767 » par
          <a href="https://sketchfab.com/3d-models/boeing-767-5c79b4502bb9415a9ce5aa30d93767af" target="_blank" rel="noopener">1883</a>
          (CC-BY-4.0)
        </small>
    </div>
  `;

  gregImg.onLoad((img) => {
    img.classList.add("greg");
    app.firstElementChild?.prepend(img);
  });
}
