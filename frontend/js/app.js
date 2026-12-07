// Application shell: login / sign up, "My CVs" dashboard, editor flow.
(function () {
  "use strict";

  const $ = function (id) { return document.getElementById(id); };
  const views = { auth: $("view-auth"), dashboard: $("view-dashboard"), editor: $("view-editor") };

  const state = {
    user: null,
    cvId: null,        // null = a new CV that has not been saved yet
    dirty: false,
    themes: [],
    themesLoaded: false,
  };

  // ---------------- helpers ----------------
  let toastTimer = null;
  function showStatus(message, type) {
    const el = $("status-message");
    el.textContent = message;
    el.className = "status-message toast " + (type || "success");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(function () { el.classList.add("hidden"); }, 5000);
  }

  function showView(name) {
    Object.keys(views).forEach(function (key) { views[key].classList.toggle("hidden", key !== name); });
    const loggedIn = !!state.user;
    $("userBadge").classList.toggle("hidden", !loggedIn);
    $("logoutBtn").classList.toggle("hidden", !loggedIn);
    window.scrollTo(0, 0);
  }

  function setError(id, message) {
    const el = $(id);
    el.textContent = message || "";
    el.classList.toggle("hidden", !message);
  }

  function setDirty(value) {
    state.dirty = value;
    $("dirtyBadge").classList.toggle("hidden", !value);
  }

  function formatDate(iso) {
    const d = new Date(iso);
    return isNaN(d) ? "" : d.toLocaleString([], { dateStyle: "medium", timeStyle: "short" });
  }

  function setUser(user) {
    state.user = user;
    $("userBadge").textContent = user ? "👤 " + user.username : "";
    if (user && user.appearance) Appearance.apply(user.appearance);   // restore the account's saved look
  }

  function confirmDiscard() {
    return !state.dirty || window.confirm("You have unsaved changes. Leave without saving?");
  }

  function downloadBlob(blob, filename) {
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = filename;
    document.body.appendChild(link);
    link.click();
    link.remove();
    setTimeout(function () { URL.revokeObjectURL(url); }, 1000);
  }

  // ---------------- authentication ----------------
  function selectAuthTab(which) {
    const login = which === "login";
    $("tab-login").classList.toggle("active", login);
    $("tab-signup").classList.toggle("active", !login);
    $("login-form").classList.toggle("hidden", !login);
    $("signup-form").classList.toggle("hidden", login);
    setError("login-error", "");
    setError("signup-error", "");
  }

  function showAuth(message) {
    state.user = null;
    $("userBadge").textContent = "";
    showView("auth");
    selectAuthTab("login");
    if (message) setError("login-error", message);
  }

  async function onLogin(event) {
    event.preventDefault();
    setError("login-error", "");
    try {
      const user = await Api.login($("loginIdentifier").value, $("loginPassword").value);
      $("loginPassword").value = "";
      setUser(user);
      await openDashboard();
    } catch (err) {
      setError("login-error", err.message);
    }
  }

  async function onSignUp(event) {
    event.preventDefault();
    setError("signup-error", "");
    const p1 = $("signupPassword").value;
    if (p1 !== $("signupPassword2").value) {
      setError("signup-error", "The two passwords do not match.");
      return;
    }
    try {
      const user = await Api.signUp($("signupUsername").value, $("signupEmail").value, p1, Appearance.current());
      $("signupPassword").value = "";
      $("signupPassword2").value = "";
      setUser(user);
      showStatus("Welcome, " + user.username + "! Your account is ready.", "success");
      await openDashboard();
    } catch (err) {
      setError("signup-error", err.message);
    }
  }

  async function onLogout() {
    if (!confirmDiscard()) return;
    await Api.logout();
    setDirty(false);
    state.cvId = null;
    showAuth();
    showStatus("You have been logged out.", "success");
  }

  // ---------------- appearance ----------------
  async function onToggleAppearance() {
    const mode = Appearance.toggle();
    if (state.user) {
      try { await Api.setAppearance(mode); } catch (err) { /* local preference still applies */ }
    }
  }

  // ---------------- dashboard ----------------
  function renderCvCards(cvs) {
    const grid = $("cv-grid");
    grid.innerHTML = "";

    if (!cvs.length) {
      const empty = document.createElement("div");
      empty.className = "empty-state";
      const h = document.createElement("h3");
      h.textContent = "No CVs yet";
      const p = document.createElement("p");
      p.textContent = "Create a new CV from scratch, or upload one you already have.";
      empty.appendChild(h);
      empty.appendChild(p);
      grid.appendChild(empty);
      return;
    }

    cvs.forEach(function (cv) {
      const card = document.createElement("article");
      card.className = "cv-card";

      const title = document.createElement("h3");
      title.textContent = cv.title;

      const who = document.createElement("p");
      who.className = "cv-card-name";
      who.textContent = cv.fullName + (cv.jobTitle ? " — " + cv.jobTitle : "");

      const meta = document.createElement("p");
      meta.className = "muted small";
      const themeName = (state.themes.find(function (t) { return t.id === cv.theme; }) || {}).name || cv.theme;
      meta.textContent = themeName + " theme · updated " + formatDate(cv.updatedAt);

      const actions = document.createElement("div");
      actions.className = "cv-card-actions";

      const edit = document.createElement("button");
      edit.type = "button";
      edit.className = "btn btn-accent btn-small";
      edit.textContent = "Edit";
      edit.addEventListener("click", function () { openCv(cv.id); });

      const dup = document.createElement("button");
      dup.type = "button";
      dup.className = "btn btn-secondary btn-small";
      dup.textContent = "Duplicate";
      dup.addEventListener("click", function () { duplicateCv(cv.id); });

      const del = document.createElement("button");
      del.type = "button";
      del.className = "btn btn-danger btn-small";
      del.textContent = "Delete";
      del.addEventListener("click", function () { deleteCv(cv); });

      actions.appendChild(edit);
      actions.appendChild(dup);
      actions.appendChild(del);

      card.appendChild(title);
      card.appendChild(who);
      card.appendChild(meta);
      card.appendChild(actions);
      grid.appendChild(card);
    });
  }

  async function openDashboard() {
    showView("dashboard");
    const grid = $("cv-grid");
    grid.innerHTML = '<p class="loading-text">Loading your CVs...</p>';
    try {
      await ensureThemes();
      renderCvCards(await Api.listCvs());
    } catch (err) {
      if (err.status !== 401) {
        grid.innerHTML = "";
        const p = document.createElement("p");
        p.className = "form-error";
        p.textContent = err.message;
        grid.appendChild(p);
      }
    }
  }

  async function deleteCv(cv) {
    if (!window.confirm('Delete "' + cv.title + '"? This cannot be undone.')) return;
    try {
      await Api.deleteCv(cv.id);
      showStatus("CV deleted.", "success");
      await openDashboard();
    } catch (err) {
      showStatus(err.message, "error");
    }
  }

  async function duplicateCv(id) {
    try {
      const cv = await Api.getCv(id);
      await Api.createCv(cv.title + " (copy)", cv.theme, cv.document);
      showStatus("CV duplicated.", "success");
      await openDashboard();
    } catch (err) {
      showStatus(err.message, "error");
    }
  }

  // ---------------- editor flow ----------------
  async function ensureThemes() {
    if (state.themesLoaded) return;
    try {
      state.themes = await Api.themes();
      state.themesLoaded = true;
      Editor.renderThemes(state.themes);
    } catch (err) {
      Editor.showThemeError(err.message);
      throw err;
    }
  }

  function openEditor(cvId, title, doc, theme, dirty) {
    state.cvId = cvId;
    $("cvTitle").value = title || "";
    Editor.load(doc, theme);
    setDirty(!!dirty);
    showView("editor");
  }

  function newCv() {
    openEditor(null, "", { sections: [] }, state.themes.length ? state.themes[0].id : "classic", false);
  }

  async function openCv(id) {
    try {
      await ensureThemes();
      const cv = await Api.getCv(id);
      openEditor(cv.id, cv.title, cv.document, cv.theme, false);
      previewCv(true);
    } catch (err) {
      showStatus(err.message, "error");
    }
  }

  async function saveCv() {
    const doc = Editor.getDocument();
    const title = $("cvTitle").value.trim();
    try {
      let cv;
      if (state.cvId) cv = await Api.updateCv(state.cvId, title, Editor.getTheme(), doc);
      else cv = await Api.createCv(title, Editor.getTheme(), doc);
      state.cvId = cv.id;
      $("cvTitle").value = cv.title;
      setDirty(false);
      showStatus("Saved to your account.", "success");
    } catch (err) {
      showStatus(err.message, "error");
    }
  }

  async function backToDashboard() {
    if (!confirmDiscard()) return;
    setDirty(false);
    await openDashboard();
  }

  async function previewCv(quiet) {
    try {
      Editor.showPreview(await Api.preview(Editor.getDocument(), Editor.getTheme()));
      if (!quiet) showStatus("Preview updated.", "success");
    } catch (err) {
      if (!quiet) showStatus(err.message, "error");
    }
  }

  async function exportCv(format) {
    try {
      const result = await Api.exportCv(Editor.getDocument(), Editor.getTheme(), format);
      let blob;
      if (result.contentBase64) {
        const binary = atob(result.contentBase64);
        const bytes = new Uint8Array(binary.length);
        for (let i = 0; i < binary.length; i++) bytes[i] = binary.charCodeAt(i);
        blob = new Blob([bytes], { type: result.mimeType });
      } else {
        blob = new Blob([result.content], { type: result.mimeType });
      }
      downloadBlob(blob, result.filename);
      showStatus("Exported " + result.filename, "success");
    } catch (err) {
      showStatus(err.message, "error");
    }
  }

  // ---------------- upload an existing CV ----------------
  function onUploadChosen(event) {
    const file = event.target.files[0];
    event.target.value = "";
    if (!file) return;

    if (/\.(pdf|docx?|odt|rtf|pages)$/i.test(file.name)) {
      showStatus("PDF and Word files can't be read. Upload a .json CV exported from this app, or a .txt / .md version.", "error");
      return;
    }
    if (file.size > 2 * 1024 * 1024) {
      showStatus("That file is too large (limit 2 MB).", "error");
      return;
    }

    const reader = new FileReader();
    reader.onload = async function () {
      try {
        await ensureThemes();
        const doc = await Api.importCv(file.name, String(reader.result));
        const baseTitle = file.name.replace(/\.[^.]+$/, "");
        openEditor(null, baseTitle, doc, state.themes[0] ? state.themes[0].id : "classic", true);
        previewCv(true);
        showStatus("CV imported. Review it, make your changes, then press Save.", "success");
      } catch (err) {
        showStatus(err.message, "error");
      }
    };
    reader.onerror = function () { showStatus("Could not read that file.", "error"); };
    reader.readAsText(file);
  }

  // ---------------- start-up ----------------
  async function start() {
    Appearance.init();
    Editor.init(function () { setDirty(true); });

    $("tab-login").addEventListener("click", function () { selectAuthTab("login"); });
    $("tab-signup").addEventListener("click", function () { selectAuthTab("signup"); });
    $("login-form").addEventListener("submit", onLogin);
    $("signup-form").addEventListener("submit", onSignUp);
    $("logoutBtn").addEventListener("click", onLogout);
    $("appearanceToggle").addEventListener("click", onToggleAppearance);

    $("newCvBtn").addEventListener("click", newCv);
    $("uploadCvBtn").addEventListener("click", function () { $("uploadCvInput").click(); });
    $("uploadCvInput").addEventListener("change", onUploadChosen);

    $("backBtn").addEventListener("click", backToDashboard);
    $("saveBtn").addEventListener("click", saveCv);
    $("cvTitle").addEventListener("input", function () { setDirty(true); });
    $("previewBtn").addEventListener("click", function () { previewCv(false); });
    $("exportHtmlBtn").addEventListener("click", function () { exportCv("html"); });
    $("exportPdfBtn").addEventListener("click", function () { exportCv("pdf"); });
    $("exportJsonBtn").addEventListener("click", function () { exportCv("json"); });

    window.addEventListener("beforeunload", function (event) {
      if (state.dirty) { event.preventDefault(); event.returnValue = ""; }
    });
    document.addEventListener("keydown", function (event) {
      if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "s" && !views.editor.classList.contains("hidden")) {
        event.preventDefault();
        saveCv();
      }
    });

    // Session expired / revoked while using the app.
    Api.setUnauthorizedHandler(function () {
      setDirty(false);
      showAuth("Your session has expired. Please log in again.");
    });

    // Returning visitor: a saved token restores the session after
    // closing the tab, logging out of the OS, or turning off the computer.
    if (Api.hasToken()) {
      try {
        setUser(await Api.me());
        await openDashboard();
        return;
      } catch (err) {
        if (err.status === 0) {          // backend not running
          showAuth(err.message);
          return;
        }
        if (err.status === 401) return;   // handler already showed the login screen
      }
    }
    showAuth();
  }

  start();
})();
