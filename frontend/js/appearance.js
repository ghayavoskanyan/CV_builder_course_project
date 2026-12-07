// Light / dark appearance. The choice is applied instantly, remembered in
// the browser, and (when logged in) saved to the account by app.js.
const Appearance = (function () {
  "use strict";

  const KEY = "cvb_appearance";

  function stored() {
    try { return localStorage.getItem(KEY); } catch (e) { return null; }
  }

  function systemDefault() {
    return window.matchMedia && window.matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light";
  }

  function current() {
    return document.documentElement.getAttribute("data-theme") === "dark" ? "dark" : "light";
  }

  function apply(mode) {
    mode = mode === "dark" ? "dark" : "light";
    document.documentElement.setAttribute("data-theme", mode);
    try { localStorage.setItem(KEY, mode); } catch (e) { /* ignore */ }
    const btn = document.getElementById("appearanceToggle");
    if (btn) {
      btn.textContent = mode === "dark" ? "☀️ Light mode" : "🌙 Dark mode";
      btn.setAttribute("aria-pressed", mode === "dark" ? "true" : "false");
    }
    return mode;
  }

  function init() { return apply(stored() || systemDefault()); }
  function toggle() { return apply(current() === "dark" ? "light" : "dark"); }

  return { init: init, apply: apply, toggle: toggle, current: current };
})();
