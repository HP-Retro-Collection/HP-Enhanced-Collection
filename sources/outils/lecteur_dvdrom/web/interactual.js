// interactual.js — couche de compatibilité des DVD-ROM InterActual (2002-2007) dans un navigateur moderne + Ruffle.
// Glissée en tête de chaque page d'origine du disque (les pages ne sont pas modifiées sur le disque).
//  - les composants ActiveX disparus sont imités : lecteur InterActual (lancements, vidéo du DVD), OneVoiceSTT (voix,
//    désactivée), SyncInfo (mémoire du nom et de la maison du joueur, gardée dans le navigateur) ;
//  - la page se présente comme Internet Explorer dans la LANGUE DU LAUNCHER (window.HPEC_LANGUE, posée par le serveur
//    avant cette couche ; 2026-11-28 : elle était figée en français) — c'est ce que les pages lisent pour choisir la langue ;
//  - Ruffle remplace les objets Flash ; les liens « javascript: » des animations s'exécutent dans la page ;
//  - RIEN ne sort vers Internet : toute ouverture de fenêtre ou de lien externe est refusée et journalisée.
(function () {
  "use strict";
  const journal = (...a) => console.log("[InterActual]", ...a);
  const LANGUE = (window.HPEC_LANGUE === "en") ? "en" : "fr";
  const LOCALE = { fr: "fr-FR", en: "en-GB" }[LANGUE];

  // 1. Se présenter comme Internet Explorer, dans la langue du launcher
  try {
    Object.defineProperty(navigator, "appName", { get: () => "Microsoft Internet Explorer" });
    Object.defineProperty(navigator, "systemLanguage", { get: () => LOCALE });
    Object.defineProperty(navigator, "userLanguage", { get: () => LOCALE });
  } catch (e) { journal("navigator", e); }

  // 1 bis. Le DVD installé (/dvd/<DVD>/…) et son cadre racine. Dans le launcher, le DVD vit dans un cadre : « top » y
  // désigne le launcher. Le serveur sert les « top. » des pages comme « __haut. » : le plus haut cadre DU DVD, posé ici.
  const m_dvd = location.pathname.match(/^\/dvd\/([^/]+)\//), DVD = m_dvd ? decodeURIComponent(m_dvd[1]) : null;
  const RACINE = DVD ? "/dvd/" + encodeURIComponent(DVD) + "/" : null;
  const haut = !RACINE ? window.top : (() => { let w = window; try { while (w.parent !== w && w.parent.location.pathname.startsWith(RACINE)) w = w.parent; } catch (e) {} return w; })();
  window.__haut = haut;
  const vers_haut = code => RACINE ? code.replace(/\bwindow\.top\b(?=\s*[.\[])/g, "window.__haut").replace(/(?<![\w.$])top(?=\s*[.\[])/g, "__haut") : code;

  // 2. Rien ne sort : fenêtres et liens externes refusés
  const local = u => { try { const x = new URL(u, location.href); return x.origin === location.origin; } catch (e) { return false; } };
  // FENÊTRES DES PAGES (2026-12-06, parcours de HPEC : « que tout s'affiche », « les liens vers une adresse web,
  // périmée ou pas, désactivés »). Les pages ouvrent des fenêtres par le RELAIS InterActual : window.open("popwin.htm"),
  // qui passe à popnew.htm, qui va à top.vari.LinkHold. Avant, la fenêtre « locale » REMPLAÇAIT la page en cours : le
  // relais (fond noir) cherchait son ouvreur, n'en trouvait pas, et restait NOIR (HP1 : liens de la barre du bas, du menu,
  // parchemins « Que puis-je dire ? »). Désormais, comme le lecteur InterActual :
  //  - la vraie destination (LinkHold) est lue tout de suite ; vers Internet → rien ne s'ouvre, la page reste où elle est ;
  //  - une page DU DISQUE (parchemins) est montrée dans une fenêtre posée PAR-DESSUS la page, à la taille qu'elle déclare ;
  //  - le script reçoit toujours une fenêtre (qu'il peut fermer : windowClose → WebPage.close()), jamais « null ».
  const fenetrePage = url => {
    const f = { closed: false, opener: window, location: { href: url || "" }, document: {}, focus() {}, blur() {},
                close() { if (f.closed) return; f.closed = true; if (url) try { window.top.postMessage({ interactual: "fermer" }, "*"); } catch (e) {} } };
    return f;
  };
  const montrerFenetre = url => {
    fetch(url).then(r => r.text()).then(t => {
      const lire = n => { const m = t.match(new RegExp('name="?' + n + '"?\\s+content="?(\\d+)', "i")); return m ? +m[1] : 0; };
      window.top.postMessage({ interactual: "fenetre", url, largeur: lire("window_width") || 700, hauteur: lire("window_height") || 450 }, "*");
    }).catch(e => journal("fenêtre de page", url, e));
  };
  window.open = (u, cible) => {
    if (/^javascript:/i.test(String(u))) { try { (0, eval)(vers_haut(decodeURIComponent(String(u).slice(11)))); } catch (e) { journal("javascript:", e); } return null; }
    if (u && local(u)) {
      let dest = new URL(u, location.href).href;
      const nom = (new URL(dest).pathname.split("/").pop() || "").toLowerCase();
      if (nom === "popwin.htm" || nom === "popnew.htm") {           // relais : la vraie destination est top.vari.LinkHold
        let lien = ""; try { lien = String(haut.vari.LinkHold || ""); } catch (e) {}
        dest = lien ? new URL(lien, dest).href : "";
        if (!dest || !local(dest)) {
          journal("lien vers Internet désactivé", lien);
          try { haut.vari.PageCheck = 0; } catch (e) {}
          // HP1 : GoLink a déjà envoyé la page vidéo sur « splash.htm » (écran « Retour », vidéo arrêtée) juste avant
          // d'ouvrir la fenêtre ; ce départ, encore en cours, est annulé : la vidéo continue, rien ne bouge
          try { const v = haut.topframe.videospace; if (v) v.stop(); } catch (e) {}
          return fenetrePage("");
        }
      }
      journal("fenêtre de page", dest); montrerFenetre(dest); return fenetrePage(dest);
    }
    journal("lien refusé", u); return fenetrePage("");
  };
  // TAILLE DÉCLARÉE (2026-12-06, parcours de HPEC : les pages de HP1 n'occupaient que la moitié de l'écran) : comme le
  // lecteur InterActual d'origine (qui donnait à sa fenêtre la taille déclarée par chaque page) et comme notre lecteur
  // natif de HP2 à HP5, la page du DVD qui déclare sa taille (meta window_width / window_height : vidéo 763 × 432,
  // bonus 763 × 498) la fait agrandir pour remplir l'écran — le lecteur web règle son facteur d'agrandissement.
  // Seules les pages du DVD lui-même le demandent (pas une fenêtre de page posée par-dessus).
  addEventListener("DOMContentLoaded", () => {
    const lire = n => { const m = document.querySelector('meta[name="' + n + '" i]'); return m ? parseInt(m.getAttribute("content"), 10) || 0 : 0; };
    const l = lire("window_width"), h = lire("window_height");
    let principal = false; try { const d = window.top.document.getElementById("dvd"); principal = !!d && d.contentWindow === haut; } catch (e) {}
    if (l > 0 && h > 0 && principal) try { window.top.postMessage({ interactual: "taille", largeur: l, hauteur: h }, "*"); } catch (e) {}
  });
  // boîtes des pages (« Micro éteint », messages de mise au point) : consignées, jamais affichées (comme le lecteur InterActual)
  window.alert = m => journal("boîte non affichée", m);
  window.confirm = m => { journal("question non affichée (oui)", m); return true; };

  // 3 bis. STOCKAGE DU DISQUE (2026-11-28) : dans la fenêtre du DVD (lecteur web), le stockage du navigateur est remplacé
  // par la mémoire tenue par la fenêtre, enregistrée dans les SAUVEGARDES du launcher (SyncInfo ci-dessous, objets
  // partagés de Ruffle) ; ce script passe avant Ruffle dans chaque page.
  try {
    const m = window.top.__memoireDVD;
    if (m && window.top !== window) Object.defineProperty(window, "localStorage", { configurable: true, get: () => m });
  } catch (e) { journal("stockage", e); }

  // 3. Mémoire du joueur (SyncInfo) : localStorage
  const memoire = {
    lire: k => { try { const v = localStorage.getItem("interactual_" + k); return v === null ? "" : v; } catch (e) { return ""; } },
    ecrire: (k, v) => { try { localStorage.setItem("interactual_" + k, String(v)); } catch (e) {} }
  };

  // 4. Composants ActiveX imités, sur les éléments <object> (repérés par leur classid)
  const CLASSES = { "E358A3BE-6E9A-4BD4-93FB-F95FAA72FC01": "lecteur", "635CDE37-D58A-4BA1-B04B-4FC26B3A96C5": "sync" };
  const genre = o => { const c = (o.getAttribute("classid") || "").toUpperCase().replace(/^CLSID:/, ""); return CLASSES[c] || "voix"; };
  const P = HTMLObjectElement.prototype;
  const methode = (nom, f) => { if (!(nom in P)) Object.defineProperty(P, nom, { value: f, configurable: true, writable: true }); };
  // lecteur InterActual : le disque est un DVD installé par Accio, servi en /dvd/<DVD>/pc/ (sa copie, jamais modifiée)
  Object.defineProperty(P, "DiscDirectory", { get() { return new URL(RACINE ? RACINE + "pc/" : "/hp1/", location.href).href; }, configurable: true });
  // Launch : aucun programme d'origine n'est lancé. La table du DVD (remplacements.json, écrite par l'importateur à côté de la
  // copie du disque) dit quoi montrer : « swf » (économiseur Flash) et « ipix » (visite à 360°) s'ouvrent PAR-DESSUS la page
  // (même présentation que les programmes en fenêtre : on les ferme pour revenir au menu) ; « projecteur » (Rappeltout, démo de
  // cartes…) : le launcher le lance dans notre lecteur (hôte du moteur Director) ; « aucun » : rien (installateurs, démos).
  let remplacements = null;
  if (RACINE) fetch(RACINE + "remplacements.json").then(r => r.json()).then(j => remplacements = j.entrees || []).catch(() => {});
  const trouver = (chemin, args) => {
    const c = String(chemin).replace(/\\/g, "/").toLowerCase(), a = (String(args || "").match(/^[A-Za-z0-9_]*/) || [""])[0].toLowerCase();
    for (const r of remplacements || []) if (c.endsWith(r.motif) && (!r.args || r.args.toLowerCase() === a)) return r;
    return null;
  };
  // la fenêtre qui montre un remplacement : dans le launcher, c'est lui qui la pose PAR-DESSUS le DVD (la racine du DVD est un
  // jeu de cadres, sur lequel rien ne se superpose) ; hors launcher (essais), la visionneuse remplace la page le temps de la voir
  const montrer = url => {
    if (haut.parent !== haut) { try { haut.parent.postMessage({ interactual: "montrer", url }, "*"); return; } catch (e) {} }
    haut.location.href = url;
  };
  methode("Launch", function (chemin, args) {
    const r = trouver(chemin, args);
    journal("Launch", chemin, args, "->", r ? r.type + " " + (r.fichier || r.projecteur || r.raison || "") : "aucun remplacement");
    if (!r) return 0;
    if (r.type === "swf") montrer("/visionneuse_swf.html?swf=" + encodeURIComponent(RACINE + r.fichier));
    else if (r.type === "ipix") montrer("/ipix.html?film=" + encodeURIComponent(RACINE + r.fichier) + "&langue=" + LANGUE);   // sa fenêtre n'a pas la mémoire du launcher
    else if (r.type === "projecteur") fetch("/api/dvd/projecteur", { method: "POST", body: JSON.stringify({ dvd: DVD, motif: r.motif, args: r.args || "" }) }).catch(() => {});
    return 0;
  });
  // Échap dans le DVD : le launcher reprend la main
  addEventListener("keydown", e => {
    if (e.key !== "Escape") return;
    if (haut.parent !== haut) try { haut.parent.postMessage({ interactual: "quitter" }, "*"); } catch (x) {}
  }, true);
  // TÉLÉCOMMANDE (2026-12-19) : pendant la vidéo du disque, flèches = choisir, Entrée = valider, Retour arrière =
  // passer la vidéo (fenetre_dvd.html, toucheVideo : la même règle pour tous les cadres)
  addEventListener("keydown", e => { try { if (window.top.toucheVideo && window.top.toucheVideo(e)) e.stopImmediatePropagation(); } catch (x) {} }, true);
  // VIDÉO DU DVD (2026-11-28, HPEC : « quelque chose n'est juste pas branché ») : dans la fenêtre du lecteur web, l'objet
  // InterActual joue VRAIMENT le DVD-Vidéo — le lecteur pose une zone sur l'objet et y fait dessiner video_dvd.exe (VLC +
  // notre module DVD) ; les commandes partent vers lui, ses événements reviennent au gestionnaire « MediaEvent » de la
  // page (balise <script for="InterActual" event="MediaEvent(…)">, qu'Internet Explorer branchait et qu'on rebranche ici).
  const hote = (() => { try { return window.top.__hote || null; } catch (e) { return null; } })();
  if (hote) {
    const v = { titre: 0, chapitre: 0, domaine: 8, etat: 0, objet: null, gestionnaire: null };
    const ETATS = { 3: 1, 4: 2 };                 // VLC lecture → 1, pause → 2 ; le reste : arrêt (0)
    const placer = () => {
      if (!v.objet || !v.objet.isConnected) return;
      const r = v.objet.getBoundingClientRect(); let x = r.left, y = r.top, w = window;
      try { while (w !== window.top) { const f = w.frameElement, fr = f.getBoundingClientRect(); x += fr.left + f.clientLeft; y += fr.top + f.clientTop; w = w.parent; } } catch (e) {}
      hote(`video zone ${x} ${y} ${r.width} ${r.height}`);
    };
    const recevoir = t => {
      const [quoi, val] = t.split(" "), n = parseInt(val, 10); let i = null, valeur = n;
      if (quoi === "title") { v.titre = n; i = 1; }
      else if (quoi === "chapter") { v.chapitre = n; i = 2; }
      else if (quoi === "domain") { v.domaine = n; i = 13; }
      else if (quoi === "etat") { v.etat = ETATS[n] || 0; i = 10; valeur = v.etat; }
      journal("vidéo", t);
      // rejoué DEPUIS ce cadre (minuterie de sa fenêtre) : les adresses relatives des pages (« harrypotter/index.html »)
      // se résolvent alors depuis la page du disque, et non depuis la fenêtre qui a reçu le message (mesuré : sinon
      // /harrypotter/index.html, page introuvable)
      if (i !== null && v.gestionnaire) setTimeout(() => { try { v.gestionnaire(i, valeur, 0, 0); } catch (e) { journal("MediaEvent", e); } }, 0);
    };
    const brancher = o => {
      if (v.objet === o) { placer(); return; }
      v.objet = o;
      const id = o.id || o.getAttribute("name") || "";
      const s = [...document.querySelectorAll("script[for]")].find(x => x.getAttribute("for") === id && /^\s*MediaEvent/i.test(x.getAttribute("event") || ""));
      if (s) {
        const params = ((s.getAttribute("event").match(/\(([^)]*)\)/) || [])[1] || "").split(",").map(p => p.trim()).filter(Boolean);
        try { v.gestionnaire = new Function(...params, vers_haut(s.text)); } catch (e) { journal("MediaEvent", e); }
      }
      window.top.__videoDVD = { recevoir, placer, joue: () => v.domaine !== 8 && !!v.objet && v.objet.isConnected };
      try { new ResizeObserver(placer).observe(o); } catch (e) {}
      addEventListener("resize", placer);
      addEventListener("pagehide", () => {          // page quittée (titre « piège », fin) : la vidéo s'arrête et s'efface
        hote("video fin");
        try { if (window.top.__videoDVD && window.top.__videoDVD.recevoir === recevoir) window.top.__videoDVD = null; } catch (e) {}
      });
      placer();
    };
    const commande = (o, c) => {                    // seulement l'objet InterActual (jamais une animation Flash)
      if (genre(o) !== "lecteur") { journal("lecteur (autre objet)", c); return 0; }
      brancher(o); hote("video cmd " + c); return 0;
    };
    const entier = x => parseInt(x, 10) || 0;
    const ecrire = (nom, f) => Object.defineProperty(P, nom, { value: f, configurable: true, writable: true });
    ecrire("Play", function () { return commande(this, "play"); });
    ecrire("PlayTitle", function (t) { return commande(this, "title " + entier(t)); });
    ecrire("PlayChapter", function (t, c) { return commande(this, "chapter " + entier(t) + " " + entier(c)); });
    ecrire("PlayTime", function (t, h, m, s) { return commande(this, `time ${entier(t)} ${entier(h)} ${entier(m)} ${entier(s)}`); });
    ecrire("Stop", function () { return commande(this, "stop"); });
    ecrire("Pause", function () { return commande(this, "pause"); });
    for (const [nom, val] of [["PlayState", () => v.etat], ["TitleNumber", () => v.titre], ["ChapterNumber", () => v.chapitre], ["Domain", () => v.domaine]])
      if (!(nom in P)) Object.defineProperty(P, nom, { get: val, configurable: true });
  }
  for (const m of ["Stop", "Play", "Pause", "Rewind", "FastForward", "NextPG", "PrevPG", "Menu", "FullScreen", "ShowControls", "HideControls", "ShowContextMenu", "SubscribeToEvent"])
    methode(m, function (...a) { journal("lecteur", m, ...a); return 0; });
  for (const m of ["PlayTitle", "PlayChapter", "PlayTime"])
    methode(m, function (...a) { journal("vidéo du DVD demandée", m, ...a); try { window.top.postMessage({ interactual: "video", action: m, args: a }, "*"); } catch (e) {} return 0; });
  // SyncInfo
  methode("ReadValue", function (k) { const v = memoire.lire(k); journal("ReadValue", k, v); return v; });
  methode("WriteValue", function (k, v) { journal("WriteValue", k, v); memoire.ecrire(k, v); return 0; });
  // OneVoiceSTT (reconnaissance vocale : désactivée, répond « rien entendu »)
  for (const m of ["SetGrammar", "SetGlobalGrammar", "RunAudioWizard"]) methode(m, function () { return 0; });
  methode("AudioSetUpCompleted", function () { return true; });   // micro « réglé » : l'aide vocale laisse continuer

  // Flash : SetVariable / GetVariable de la page vers l'animation. Ruffle remplace l'animation par un élément
  // <ruffle-embed>/<ruffle-object> (enfant ou voisin de l'<object>) où le pont expose ces méthodes par ExternalInterface.
  const lecteurFlash = o => {
    if (/^RUFFLE-/.test(o.nodeName)) return o;
    const r = o.querySelector("ruffle-embed, ruffle-object, ruffle-player");
    if (r) return r;
    const s = o.nextElementSibling; return s && /^RUFFLE-/.test(s.nodeName) ? s : null;
  };
  const enAttente = new Map();          // l'animation n'a pas encore chargé le pont : on rejoue dès qu'il répond
  methode("SetVariable", function (n, v) {
    const r = lecteurFlash(this);
    if (r && typeof r.SetVariable === "function") { try { return r.SetVariable(String(n), String(v)); } catch (e) { journal("SetVariable", n, e); } }
    const cle = this; if (!enAttente.has(cle)) enAttente.set(cle, []);
    enAttente.get(cle).push([n, v]); journal("SetVariable en attente", n, v);
    const essai = (k = 0) => setTimeout(() => {
      const r2 = lecteurFlash(cle);
      if (r2 && typeof r2.SetVariable === "function") { for (const [a, b] of enAttente.get(cle) || []) try { r2.SetVariable(String(a), String(b)); } catch (e) {} enAttente.delete(cle); }
      else if (k < 50) essai(k + 1);
    }, 200);
    if (enAttente.get(cle).length === 1) essai();
  });
  methode("GetVariable", function (n) {
    const r = lecteurFlash(this);
    if (r && typeof r.GetVariable === "function") { try { const v = r.GetVariable(String(n)); return v === undefined || v === null ? null : String(v); } catch (e) {} }
    return null;
  });
  methode("GetStatus", function () { return 0; });
  methode("GetLanguage", function () { return LANGUE; });

  // 5. Ruffle : réglages (les animations parlent à leur page ; liens « javascript: » autorisés, le reste filtré ci-dessus)
  window.RufflePlayer = window.RufflePlayer || {};
  window.RufflePlayer.config = Object.assign({ autoplay: "on", unmuteOverlay: "hidden", splashScreen: false, letterbox: "on",
    allowScriptAccess: true, openUrlMode: "allow", allowNetworking: "all", logLevel: "warn", publicPath: "/ruffle/" }, window.RufflePlayer.config || {});

  // 6. fscommand : Ruffle les remet au lecteur ; on les transmet à <id>_DoFSCommand comme le faisait Internet Explorer
  const brancher = el => {
    if (el.__interactual) return; el.__interactual = true;
    const id = el.id || el.getAttribute("name");
    el.onFSCommand = (c, a) => { journal("fscommand", id, c, a); const f = window[id + "_DoFSCommand"]; if (typeof f === "function") f(c, a); return true; };
  };
  new MutationObserver(ms => { for (const m of ms) for (const n of m.addedNodes) if (n.nodeName && /^RUFFLE-(OBJECT|EMBED|PLAYER)$/.test(n.nodeName)) brancher(n); })
    .observe(document.documentElement, { childList: true, subtree: true });
  journal("prêt", location.pathname);
})();
