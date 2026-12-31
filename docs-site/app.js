const projects = [
  {
    repo: "LightSuite", initials: "LS", kind: "system", category: "APP HUB · SYSTEM",
    description: "Install, update and control the Light family from one dashboard while each app keeps its own process and settings.",
    image: "docs/screenshots/updates.png", demo: "docs/screenshots/demo.gif", alt: "LightSuite dashboard with app updates",
    chips: ["Verified updates", "LightLink", "Native Win32"],
    product: "One dashboard for installed versions, available updates, app pages and mirrored live controls. Downloads are checked against SHA-256 sidecars; apps stay standalone and own their settings.",
    features: ["Install, update, open, close and uninstall from Home.", "Mirror controls over LightLink without duplicating the app process.", "Run silently, minimized or with the quick panel."],
    engineering: "Native Win32 and C++17. Core catalog and protocol logic is separated from platform jobs and UI. LightLink uses atomic state snapshots and ordered command files; downloads use WinHTTP and BCrypt SHA-256.",
    paths: "src/core · src/platform · src/ui · src/tests", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 UCRT64 · app, setup, tests and render harness"
  },
  {
    repo: "LightExplorer", initials: "EX", kind: "files", category: "FILE MANAGER · FILES",
    description: "A fast native file manager with tabs, multiple views, preview and details panes, and real Windows file operations.",
    image: "docs/screenshots/thispc.png", demo: "docs/screenshots/demo.gif", alt: "LightExplorer file manager window",
    chips: ["Windows shell", "Tabs", "Async previews"],
    product: "Tabs, history, search, multiple layouts, preview and details panes, real file operations, and a classic Windows shell context menu.",
    features: ["Open common file types in the native preview pane.", "Keep columns, views and window state across sessions.", "Optional per-user Explorer integration."],
    engineering: "C++17 and Win32. Pure model logic, platform services and UI are separated; shell icons and thumbnails resolve asynchronously, and file operations use native Windows APIs.",
    paths: "src/core · src/platform · src/ui · src/tests", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 UCRT64 · tests, app, DEV app, setup and render harness"
  },
  {
    repo: "LightAPO", initials: "AP", kind: "media", category: "AUDIO PROCESSING · MEDIA",
    description: "Equalizer, per-app mixer, limiter, recorder and device controls in one Windows audio toolkit.",
    image: "docs/screenshots/main-window.png", demo: "docs/screenshots/demo.gif", alt: "LightAPO equalizer and audio controls",
    chips: ["31-band EQ", "Audio Processing Object", "Win32"],
    product: "A 31-band EQ, presets, per-app mixer, soft limiter, flat recorder, microphone tools and supported Realtek controls.",
    features: ["Save EQ-only, EQ + Mixer, or EQ + Mixer + Limiter presets.", "Use the tray panel and global recording shortcut.", "Check readiness and repair the audio installation."],
    engineering: "Native C++17/Win32 GUI plus a Windows Audio Processing Object DLL. Shared audio engine code is tested separately from the COM surface.",
    paths: "src/apo · src/common · src/gui · src/setup", build: "cmd /c scripts\\build.bat", requires: "Visual Studio · Desktop development with C++ · x64"
  },
  {
    repo: "LightTaskMgr", initials: "TM", kind: "system", category: "TASK MANAGER · SYSTEM",
    description: "Processes, performance, startup, services and users with a process tree and tools for stubborn apps.",
    image: "docs/screenshots/hero-processes.png", alt: "LightTaskMgr process manager",
    chips: ["Process tree", "Live metrics", "Native C++"],
    product: "Processes, performance, startup, users, services and details with a process tree, filters, alerts and locked-file search.",
    features: ["End, suspend, resume, set priority or switch Efficiency mode.", "Inspect process trees and real app icons.", "Keep sortable per-page columns and app history."],
    engineering: "Native Win32/C++17 with a live process model, system counters and a windowless fake-platform harness for core flows.",
    paths: "src/core · src/platform · src/ui · src/tests", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 UCRT64 · g++, windres and objdump"
  },
  {
    repo: "LightCompressor", initials: "CO", kind: "files", category: "ARCHIVES · FILES",
    description: "Create compact archives, browse and extract common formats, and use optional Explorer integration.",
    image: "docs/screenshots/main-light.png", alt: "LightCompressor archive window",
    chips: [".lcp", "ZIP · 7z · tar", "Safe extraction"],
    product: "Compress files and folders, browse archive contents and extract existing archives with optional Explorer integration.",
    features: ["Use the native .lcp format alongside ZIP, 7z and tar variants.", "Inspect archive contents before extracting.", "Keep file handling in-process without a separate archiver."],
    engineering: "Native Win32/C++ with in-process archive handling. Every extracted path is validated as a safe relative path before writing; failed extraction removes partial output.",
    paths: "src/core · src/platform · src/ui · src/tests", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 on PATH · full build includes tests"
  },
  {
    repo: "LightCleaner", initials: "CL", kind: "system", category: "CLEANUP & TUNING · SYSTEM",
    description: "Review junk before cleaning, protect session data, and apply reversible Windows tuning and debloat changes.",
    image: "docs/screenshots/clean-standard.png", demo: "docs/screenshots/demo.gif", alt: "LightCleaner analyze and clean page",
    chips: ["Winapp2.ini", "Reversible", "Session Guard"],
    product: "Analyze junk, choose a cleaning level, manage startup and uninstall apps, then tune or debloat Windows with reversible changes.",
    features: ["Session Guard protects cookies and login data from accidental cleaning.", "Bundled Winapp2.ini rules, exclusions and per-item previews.", "Revert supported system changes from the app."],
    engineering: "Native C++/Win32. Cleanup rules, system operations and UI are kept behind platform seams; tests use in-memory fakes and verify reversible operations.",
    paths: "src/core · src/platform · src/ui · src/tests", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 UCRT64 · g++ and windres"
  },
  {
    repo: "LightMusic", initials: "MU", kind: "media", category: "MUSIC PLAYER · MEDIA",
    description: "Local library, Radio Browser, YouTube, playlists and ReplayGain in a focused native player.",
    image: "docs/screenshots/main-window.png", demo: "docs/screenshots/demo.gif", alt: "LightMusic library and player",
    chips: ["11 formats", "Offline library", "Media keys"],
    product: "Search a local library, play Radio Browser stations, browse YouTube, manage playlists and use ReplayGain in a dedicated Player view.",
    features: ["Read 11 common audio formats with local metadata and covers.", "Use global media keys and a compact tray panel.", "Import or export a portable profile."],
    engineering: "Native Win32/C++ with statically linked decoders. Local playback stays available offline; online sources are integrated without embedding a browser engine.",
    paths: "src/core · src/platform · src/ui · src/tests", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 · g++, gcc and windres"
  },
  {
    repo: "LightAPM", initials: "AM", kind: "system", category: "GAMING OVERLAY · SYSTEM",
    description: "Track key presses and clicks, see session history and place a configurable system overlay over games.",
    image: "docs/screenshots/feature-apm.png", demo: "docs/screenshots/demo.gif", alt: "LightAPM action counter and session view",
    chips: ["ETW FPS", "Hardware sensors", "No game injection"],
    product: "Count keyboard and mouse actions, record sessions and show the stats that matter in a movable overlay.",
    features: ["Show APM, FPS, keys, clicks and hardware stats.", "Read FPS from ETW present events without injecting into games.", "Keep session history and tray controls close at hand."],
    engineering: "Native Win32 app. Uses ETW for present events, PDH and D3DKMT for system metrics, and signed PawnIO for CPU temperature with other sources as fallbacks.",
    paths: "src/core · src/platform · src/ui · src/tests", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 · g++ and windres"
  },
  {
    repo: "LightMonitor", initials: "MO", kind: "system", category: "DISPLAY CONTROL · SYSTEM",
    description: "Control brightness, contrast, color presets and input across mixed-brand monitors, plus a software color layer.",
    image: "docs/screenshots/feature-hardware.png", demo: "docs/screenshots/demo.gif", alt: "LightMonitor physical display controls",
    chips: ["DDC/CI", "Multi-monitor", "CLI"],
    product: "Adjust supported physical monitor controls and apply a software color layer across the desktop.",
    features: ["Control brightness, contrast, RGB gains, color preset and input.", "See capabilities reported by each display.", "Use the tray panel or script monitor settings from the CLI."],
    engineering: "Native Windows C/C++ with DDC/CI for physical displays and a separate software layer for temperature, hue, saturation and related color controls.",
    paths: "src · GUI, CLI and setup targets", build: "cmd /c scripts\\build.bat", requires: "MinGW-w64 · gcc, g++ and windres"
  },
  {
    repo: "LightPreview", initials: "PV", kind: "files", category: "FILE PREVIEW · FILES",
    description: "Select a file in Explorer and press Space to preview it without opening a full editor.",
    image: "docs/screenshots/main.png", demo: "docs/screenshots/demo.gif", alt: "LightPreview file preview window",
    chips: ["Shell integration", "Images & docs", "Portable"],
    product: "Preview files from Explorer, then return to the folder in one key. Readers cover image, document and media types described in the project guide.",
    features: ["Work as a lightweight companion to the existing shell.", "Run as one portable app.", "Keep preview navigation focused on keyboard and file selection."],
    engineering: "C++17, native Win32 and C++/WinRT with a recent Windows SDK. Build checks cover native readers, navigation, imports and the executable size budget.",
    paths: "Source map: docs/guide.md", build: ".\\scripts\\build.bat", requires: "Visual Studio 2022+ · Desktop development with C++ · x64"
  },
  {
    repo: "LightTranscribe", initials: "TR", kind: "media", category: "SPEECH TO TEXT · MEDIA",
    description: "Turn links and video files into searchable transcripts, subtitles and structured text on your PC.",
    image: "docs/screenshots/main.png", alt: "LightTranscribe transcription workspace",
    chips: ["Batch jobs", "YouTube lists", "Whisper"],
    product: "Transcribe video files and online links, run batches and YouTube lists, and save subtitles or structured text.",
    features: ["Export subtitle files, Markdown and JSONL.", "Queue multiple jobs.", "Run the transcription workflow on your PC after the required tools and models are available."],
    engineering: "Native C++ Windows application. whisper.cpp, yt-dlp, Deno, Whisper models and Silero VAD are downloaded when needed rather than bundled into the app.",
    paths: "Build and end-to-end instructions live in the README.", build: "cmd /c scripts\\build.bat", requires: "Visual Studio C++ tools · tests and executable-size checks"
  },
  {
    repo: "LightConvert", initials: "CV", kind: "files", category: "FILE CONVERSION · FILES",
    description: "Convert images, documents, tables, audio, video and archives locally from one portable app.",
    image: "docs/screenshots/main-window.png", alt: "LightConvert conversion window",
    chips: ["Offline", "Broad formats", "Win32"],
    product: "Convert common media and documents locally without a cloud account or admin rights.",
    features: ["Handle image, PDF, document, table, audio, video and archive workflows.", "Choose source and output formats in one app.", "Use a portable single-executable workflow."],
    engineering: "Native C++17/Win32. Uses Windows media, image, PDF and drawing components; support includes libwebp and OGG decoding, with Windows tar tooling for archive formats.",
    paths: "Source and format support are documented in the README.", build: ".\\scripts\\build.bat", requires: "MinGW-w64 UCRT64 · g++, windres and libwebp"
  },
  {
    repo: "LightDataDiff", initials: "DD", kind: "data", category: "DATA COMPARISON · DATA",
    description: "Compare CSV files and Excel workbooks by key, then inspect every added, removed and changed cell.",
    image: "docs/screenshots/main.png", alt: "LightDataDiff table comparison",
    chips: ["CSV", "XLSX", "Portable"],
    product: "Compare two tabular files using a key column, then review added, removed and changed records and cells.",
    features: ["Show exact cell-level differences.", "Use a small portable app with no installer.", "Keep data comparison local."],
    engineering: "Native C++17 for Windows. The project has no other dependencies; the build runs tests and checks executable size and imported DLLs.",
    paths: "SPEC.md defines matching and comparison behavior.", build: ".\\scripts\\build.bat", requires: "Visual Studio 2022+ · Desktop development with C++ · x64"
  },
  {
    repo: "LightCut", initials: "CT", kind: "media", category: "VIDEO CUTTING · MEDIA",
    description: "Cut and join MP4, MOV and M4V clips without re-encoding or a bundled media framework.",
    image: "docs/screenshots/main-window.png", demo: "docs/screenshots/demo.gif", alt: "LightCut video trim and join workspace",
    chips: ["Fast remux", "No FFmpeg", "Small executable"],
    product: "Cut and join MP4, MOV and M4V video clips while preserving the encoded media streams.",
    features: ["Skip a full encode pass for fast, lossless cuts.", "Use a compact app without FFmpeg or an installer.", "See exact format and cut behavior in SPEC.md."],
    engineering: "Native C++/Win32. The build runs tests and fuzz-oriented checks, and enforces an executable-size ceiling plus a Windows-only import policy.",
    paths: "SPEC.md records container and cut decisions.", build: ".\\scripts\\build.bat", requires: "MSYS2 UCRT64 · MinGW GCC"
  }
];

const rawImage = (repo, path) => `https://raw.githubusercontent.com/LightSuite/${repo}/main/${path}`;
const escapeHTML = value => String(value).replace(/[&<>"']/g, char => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[char]));
const productGrid = document.querySelector("#product-grid");
const detailList = document.querySelector("#detail-list");
const iconNames = { LightSuite: "suite", LightExplorer: "explorer", LightAPO: "apo", LightTaskMgr: "taskmgr", LightCompressor: "compressor", LightCleaner: "cleaner", LightMusic: "music", LightAPM: "apm", LightMonitor: "monitor", LightPreview: "preview", LightTranscribe: "transcribe", LightConvert: "convert", LightDataDiff: "datadiff", LightCut: "cut" };
const iconClass = name => `icon-${iconNames[name]}`;

for (const [index, project] of projects.entries()) {
  const card = document.createElement("article");
  card.className = "product-card";
  card.dataset.kind = project.kind;
  card.dataset.search = [project.repo, project.category, project.description, project.product, ...project.features, ...project.chips, project.engineering].join(" ").toLowerCase();
  const imageURL = rawImage(project.repo, project.image);
  card.innerHTML = `<a class="card-image" href="#${escapeHTML(project.repo.toLowerCase())}" aria-label="Open ${escapeHTML(project.repo)} guide"><img src="${imageURL}" alt="${escapeHTML(project.alt)}" loading="lazy"><span class="image-index">${String(index + 1).padStart(2,"0")} / ${escapeHTML(project.category.split(" · ")[0])}</span></a><div class="card-content"><div class="card-title-row"><span class="app-icon ${iconClass(project.repo)}">${escapeHTML(project.initials)}</span><div><h3>${escapeHTML(project.repo)}</h3><p class="category">${escapeHTML(project.category)}</p></div><span class="card-arrow" aria-hidden="true">↗</span></div><p>${escapeHTML(project.description)}</p><div class="chips">${project.chips.map(chip => `<span>${escapeHTML(chip)}</span>`).join("")}</div><a class="text-link" href="#${escapeHTML(project.repo.toLowerCase())}">Product &amp; engineering <span>→</span></a></div>`;
  productGrid.append(card);

  const detail = document.createElement("details");
  detail.className = "project-detail";
  detail.id = project.repo.toLowerCase();
  const visual = project.demo || project.image;
  const visualAlt = project.demo ? `${project.repo} product walkthrough` : project.alt;
  detail.innerHTML = `<summary><span class="detail-number">${String(index + 1).padStart(2,"0")}</span><span class="detail-name">${escapeHTML(project.repo)}</span><span class="detail-subtitle">${escapeHTML(project.description)}</span><span class="chevron" aria-hidden="true">+</span></summary><div class="detail-body"><img class="detail-shot" src="${rawImage(project.repo, visual)}" alt="${escapeHTML(visualAlt)}" loading="lazy"><div class="detail-copy"><div><h4>Product</h4><p>${escapeHTML(project.product)}</p><ul>${project.features.map(feature => `<li>${escapeHTML(feature)}</li>`).join("")}</ul></div><div><h4>Engineering</h4><p>${escapeHTML(project.engineering)}</p><p class="code-path">${escapeHTML(project.paths)}</p><p class="build-line"><b>Build</b><code>${escapeHTML(project.build)}</code><span>${escapeHTML(project.requires)}</span></p></div><div class="detail-links"><a href="https://github.com/LightSuite/${project.repo}#readme" target="_blank" rel="noopener noreferrer">Repository &amp; README ↗</a><a href="https://github.com/LightSuite/${project.repo}/releases/latest" target="_blank" rel="noopener noreferrer">Latest release ↗</a></div></div></div>`;
  detailList.append(detail);
}

const search = document.querySelector("#product-search");
const filters = [...document.querySelectorAll(".filter")];
const cards = [...document.querySelectorAll(".product-card")];
const resultCount = document.querySelector("#result-count");
const emptyState = document.querySelector("#empty-state");
let activeFilter = "all";
function updateCatalog() {
  const query = search.value.trim().toLowerCase();
  let visible = 0;
  for (const card of cards) {
    const matches = (activeFilter === "all" || card.dataset.kind === activeFilter) && card.dataset.search.includes(query);
    card.hidden = !matches;
    if (matches) visible++;
  }
  resultCount.textContent = `Showing ${visible} of ${projects.length} products`;
  emptyState.hidden = visible !== 0;
}
filters.forEach(button => button.addEventListener("click", () => {
  activeFilter = button.dataset.filter;
  filters.forEach(item => {
    const selected = item === button;
    item.classList.toggle("active", selected);
    item.setAttribute("aria-pressed", String(selected));
  });
  updateCatalog();
}));
search.addEventListener("input", updateCatalog);
document.addEventListener("keydown", event => {
  if (event.key === "/" && !event.ctrlKey && !event.metaKey && !["INPUT","TEXTAREA"].includes(document.activeElement.tagName)) {
    event.preventDefault(); search.focus();
  }
  if (event.key === "Escape" && document.activeElement === search) { search.value = ""; updateCatalog(); search.blur(); }
});
function openGuideFromHash() {
  if (!location.hash) return;
  const target = document.querySelector(location.hash);
  if (target instanceof HTMLDetailsElement) target.open = true;
}
window.addEventListener("hashchange", openGuideFromHash);
openGuideFromHash();
document.querySelector("#year").textContent = new Date().getFullYear();
