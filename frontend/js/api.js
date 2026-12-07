// Thin JSON client for the C++ backend. Holds the session token.
const Api = (function () {
  "use strict";

  const TOKEN_KEY = "cvb_token";
  let onUnauthorized = null;

  function ApiError(message, status) {
    this.name = "ApiError";
    this.message = message;
    this.status = status;
  }
  ApiError.prototype = Object.create(Error.prototype);

  function getToken() {
    try { return localStorage.getItem(TOKEN_KEY) || ""; } catch (e) { return ""; }
  }
  function setToken(token) {
    try {
      if (token) localStorage.setItem(TOKEN_KEY, token);
      else localStorage.removeItem(TOKEN_KEY);
    } catch (e) { /* storage unavailable */ }
  }

  async function request(method, path, body, useAuth) {
    const headers = {};
    if (body !== undefined) headers["Content-Type"] = "application/json";
    const token = getToken();
    if (useAuth && token) headers["Authorization"] = "Bearer " + token;

    let response;
    try {
      response = await fetch(API_BASE_URL + path, {
        method: method,
        headers: headers,
        body: body !== undefined ? JSON.stringify(body) : undefined,
      });
    } catch (err) {
      throw new ApiError("Could not reach the server. Start the backend with: cv_builder --server", 0);
    }

    let data = null;
    try { data = await response.json(); } catch (err) { /* non-JSON response */ }

    if (!response.ok || !data || data.success === false) {
      if (response.status === 401 && useAuth && onUnauthorized) onUnauthorized();
      throw new ApiError((data && data.message) || "Request failed (" + response.status + ").", response.status);
    }
    return data;
  }

  return {
    ApiError: ApiError,
    getToken: getToken,
    hasToken: function () { return !!getToken(); },
    setUnauthorizedHandler: function (fn) { onUnauthorized = fn; },

    // --- accounts ---
    signUp: async function (username, email, password, appearance) {
      const d = await request("POST", "/api/auth/signup",
        { username: username, email: email, password: password, appearance: appearance }, false);
      setToken(d.token);
      return d.user;
    },
    login: async function (identifier, password) {
      const d = await request("POST", "/api/auth/login", { identifier: identifier, password: password }, false);
      setToken(d.token);
      return d.user;
    },
    logout: async function () {
      try { await request("POST", "/api/auth/logout", {}, true); } catch (e) { /* ignore */ }
      setToken("");
    },
    me: async function () { return (await request("GET", "/api/auth/me", undefined, true)).user; },
    setAppearance: async function (appearance) {
      return (await request("PUT", "/api/me/preferences", { appearance: appearance }, true)).user;
    },

    // --- saved CVs ---
    listCvs: async function () { return (await request("GET", "/api/cvs", undefined, true)).cvs; },
    getCv: async function (id) { return (await request("GET", "/api/cvs/" + encodeURIComponent(id), undefined, true)).cv; },
    createCv: async function (title, theme, doc) {
      return (await request("POST", "/api/cvs", { title: title, theme: theme, document: doc }, true)).cv;
    },
    updateCv: async function (id, title, theme, doc) {
      return (await request("PUT", "/api/cvs/" + encodeURIComponent(id),
        { title: title, theme: theme, document: doc }, true)).cv;
    },
    deleteCv: async function (id) { await request("DELETE", "/api/cvs/" + encodeURIComponent(id), undefined, true); },
    importCv: async function (filename, content) {
      return (await request("POST", "/api/cvs/import", { filename: filename, content: content }, true)).document;
    },

    // --- rendering (public) ---
    themes: async function () { return (await request("GET", "/api/themes", undefined, false)).themes; },
    preview: async function (doc, theme) {
      return (await request("POST", "/api/preview", { document: doc, theme: theme }, false)).html;
    },
    exportCv: async function (doc, theme, format) {
      return await request("POST", "/api/export", { document: doc, theme: theme, format: format }, false);
    },
  };
})();
