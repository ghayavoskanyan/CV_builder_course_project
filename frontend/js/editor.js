// The CV form: converts between the on-screen form and the JSON Document
// format shared with the backend (fullName, jobTitle, photo, sections[]).
const Editor = (function () {
  "use strict";

  const PERSONAL_KEYS = { Email: "email", Phone: "phone", Location: "location", Link: "link" };
  const EXPERIENCE_MAP = { role: "Role", company: "Company", duration: "Duration", details: "Details" };
  const EDUCATION_MAP = { degree: "Degree", institution: "Institution", year: "Year", notes: "Notes" };
  const PROJECT_MAP = { project: "Project", stack: "Stack", details: "Details" };
  const EXTRA_TYPES = ["CERTIFICATIONS", "LANGUAGES", "CUSTOM"];
  const DEFAULT_NAME = "Untitled Candidate";

  let selectedTheme = "classic";
  let photoData = null;
  let photoMimeType = null;
  let changeHandler = function () {};
  let suppress = false;

  // Data the form has no inputs for is carried along so editing never loses it.
  let extraPersonalFields = [];   // personal fields with unknown keys
  let preservedSections = [];     // structured sections that are not editable here

  const $ = function (id) { return document.getElementById(id); };
  const els = {
    form: $("cv-form"),
    themeList: $("theme-list"),
    previewFrame: $("preview-frame"),
    usePhoto: $("usePhoto"),
    photoUploadArea: $("photo-upload-area"),
    photoInput: $("photoInput"),
    photoPreview: $("photoPreview"),
    photoPreviewImg: $("photoPreviewImg"),
    removePhoto: $("removePhoto"),
    experienceList: $("experience-list"),
    educationList: $("education-list"),
    projectsList: $("projects-list"),
    extraList: $("extra-list"),
    experienceTemplate: $("experience-template"),
    educationTemplate: $("education-template"),
    projectTemplate: $("project-template"),
    extraTemplate: $("extra-template"),
  };

  function notifyChange() { if (!suppress) changeHandler(); }

  // ---------------- entry cards ----------------
  function addCard(listEl, templateEl, values) {
    const clone = templateEl.content.cloneNode(true);
    const card = clone.querySelector(".entry-card");
    card.querySelector(".remove-entry").addEventListener("click", function () {
      card.remove();
      notifyChange();
    });
    if (values) {
      Object.keys(values).forEach(function (field) {
        const input = card.querySelector('[data-field="' + field + '"]');
        if (input) input.value = values[field];
      });
    }
    listEl.appendChild(clone);
    return card;
  }

  function entryToValues(entry, fieldMap) {
    const byKey = {};
    entry.forEach(function (pair) { byKey[pair.key] = pair.value; });
    const values = {};
    Object.keys(fieldMap).forEach(function (field) { values[field] = byKey[fieldMap[field]] || ""; });
    return values;
  }

  function collectEntries(listEl, fieldMap) {
    const entries = [];
    listEl.querySelectorAll(".entry-card").forEach(function (card) {
      const entry = [];
      Object.keys(fieldMap).forEach(function (field) {
        const input = card.querySelector('[data-field="' + field + '"]');
        const value = input ? input.value.trim() : "";
        if (value) entry.push({ key: fieldMap[field], value: value });
      });
      if (entry.length > 0) entries.push(entry);
    });
    return entries;
  }

  // ---------------- form -> document ----------------
  function getDocument() {
    const val = function (id) { return $(id).value.trim(); };
    const sections = [];

    const personal = [];
    Object.keys(PERSONAL_KEYS).forEach(function (key) {
      const v = val(PERSONAL_KEYS[key]);
      if (v) personal.push({ key: key, value: v });
    });
    extraPersonalFields.forEach(function (f) { personal.push(f); });
    if (personal.length) {
      sections.push({ type: "PERSONAL_INFO", title: "Personal Information", order: 0, fields: personal, entries: [] });
    }

    const summary = val("summary");
    if (summary) {
      sections.push({ type: "SUMMARY", title: "Professional Summary", order: 1,
                      fields: [{ key: "", value: summary }], entries: [] });
    }

    const exp = collectEntries(els.experienceList, EXPERIENCE_MAP);
    if (exp.length) sections.push({ type: "WORK_EXPERIENCE", title: "Work Experience", order: 2, fields: [], entries: exp });

    const edu = collectEntries(els.educationList, EDUCATION_MAP);
    if (edu.length) sections.push({ type: "EDUCATION", title: "Education", order: 3, fields: [], entries: edu });

    const skills = val("skills").split("\n").map(function (s) { return s.trim(); }).filter(Boolean);
    if (skills.length) {
      sections.push({ type: "SKILLS", title: "Skills", order: 4,
                      fields: skills.map(function (s) { return { key: "", value: s }; }), entries: [] });
    }

    const projects = collectEntries(els.projectsList, PROJECT_MAP);
    if (projects.length) sections.push({ type: "PROJECTS", title: "Projects", order: 5, fields: [], entries: projects });

    let extraOrder = 6;
    els.extraList.querySelectorAll(".entry-card").forEach(function (card) {
      const title = card.querySelector('[data-field="title"]').value.trim();
      const lines = card.querySelector('[data-field="lines"]').value
        .split("\n").map(function (s) { return s.trim(); }).filter(Boolean);
      if (!lines.length) return;
      sections.push({
        type: card.dataset.type || "CUSTOM",
        title: title || "Additional",
        order: extraOrder++,
        fields: lines.map(function (l) { return { key: "", value: l }; }),
        entries: [],
      });
    });
    preservedSections.forEach(function (s) {
      sections.push(Object.assign({}, s, { order: extraOrder++ }));
    });

    const doc = { fullName: val("fullName") || DEFAULT_NAME, jobTitle: val("jobTitle"), photo: null, sections: sections };
    if (els.usePhoto.checked && photoData) {
      doc.photo = { mimeType: photoMimeType || "image/jpeg", data: photoData };
    }
    return doc;
  }

  // ---------------- document -> form ----------------
  function clearForm() {
    els.form.reset();
    els.experienceList.innerHTML = "";
    els.educationList.innerHTML = "";
    els.projectsList.innerHTML = "";
    els.extraList.innerHTML = "";
    extraPersonalFields = [];
    preservedSections = [];
    setPhoto(null, null);
  }

  function setPhoto(data, mime) {
    photoData = data;
    photoMimeType = mime;
    els.usePhoto.checked = !!data;
    els.photoUploadArea.classList.toggle("hidden", !data);
    els.photoPreview.classList.toggle("hidden", !data);
    els.photoInput.value = "";
    if (data) els.photoPreviewImg.src = "data:" + (mime || "image/jpeg") + ";base64," + data;
    else els.photoPreviewImg.removeAttribute("src");
  }

  function setTheme(id) {
    selectedTheme = id;
    els.themeList.querySelectorAll(".theme-card").forEach(function (card) {
      const radio = card.querySelector("input");
      const on = radio.value === id;
      radio.checked = on;
      card.classList.toggle("selected", on);
    });
  }

  function load(doc, themeId) {
    suppress = true;
    clearForm();
    doc = doc || {};

    $("fullName").value = doc.fullName && doc.fullName !== DEFAULT_NAME ? doc.fullName : "";
    $("jobTitle").value = doc.jobTitle || "";
    if (doc.photo && doc.photo.data) setPhoto(doc.photo.data, doc.photo.mimeType);

    const skillLines = [];
    const summaryLines = [];
    (doc.sections || []).forEach(function (section) {
      const fields = section.fields || [];
      const entries = section.entries || [];
      switch (section.type) {
        case "PERSONAL_INFO":
          fields.forEach(function (f) {
            if (PERSONAL_KEYS[f.key]) $(PERSONAL_KEYS[f.key]).value = f.value;
            else extraPersonalFields.push({ key: f.key, value: f.value });
          });
          break;
        case "SUMMARY":
          fields.forEach(function (f) { summaryLines.push(f.value); });
          break;
        case "WORK_EXPERIENCE":
          entries.forEach(function (e) { addCard(els.experienceList, els.experienceTemplate, entryToValues(e, EXPERIENCE_MAP)); });
          break;
        case "EDUCATION":
          entries.forEach(function (e) { addCard(els.educationList, els.educationTemplate, entryToValues(e, EDUCATION_MAP)); });
          break;
        case "SKILLS":
          fields.forEach(function (f) { skillLines.push(f.value); });
          break;
        case "PROJECTS":
          entries.forEach(function (e) { addCard(els.projectsList, els.projectTemplate, entryToValues(e, PROJECT_MAP)); });
          break;
        default:
          if (EXTRA_TYPES.indexOf(section.type) !== -1 && entries.length === 0) {
            const card = addCard(els.extraList, els.extraTemplate, {
              title: section.title || "",
              lines: fields.map(function (f) { return f.value; }).join("\n"),
            });
            card.dataset.type = section.type;
          } else {
            preservedSections.push(section);
          }
      }
    });
    $("summary").value = summaryLines.join("\n");
    $("skills").value = skillLines.join("\n");

    if (!els.experienceList.children.length) addCard(els.experienceList, els.experienceTemplate);
    if (!els.educationList.children.length) addCard(els.educationList, els.educationTemplate);

    setTheme(themeId || selectedTheme);
    els.previewFrame.innerHTML = '<p class="preview-placeholder">Click Preview to see your CV.</p>';
    suppress = false;
  }

  function reset() { load({ sections: [] }, selectedTheme); }

  // ---------------- init ----------------
  function renderThemes(themes) {
    els.themeList.innerHTML = "";
    themes.forEach(function (theme) {
      const card = document.createElement("label");
      card.className = "theme-card";

      const radio = document.createElement("input");
      radio.type = "radio";
      radio.name = "theme";
      radio.value = theme.id;

      const swatch = document.createElement("span");
      swatch.className = "theme-swatch";
      swatch.style.background = theme.primaryColor;

      const info = document.createElement("div");
      info.className = "theme-info";
      const h3 = document.createElement("h3");
      h3.textContent = theme.name;
      const p = document.createElement("p");
      p.textContent = theme.description;
      info.appendChild(h3);
      info.appendChild(p);

      card.appendChild(radio);
      card.appendChild(swatch);
      card.appendChild(info);
      radio.addEventListener("change", function () { setTheme(theme.id); notifyChange(); });
      els.themeList.appendChild(card);
    });
    if (themes.length && !themes.some(function (t) { return t.id === selectedTheme; })) selectedTheme = themes[0].id;
    setTheme(selectedTheme);
  }

  function showThemeError(message) {
    els.themeList.innerHTML = "";
    const p = document.createElement("p");
    p.className = "loading-text";
    p.textContent = message;
    els.themeList.appendChild(p);
  }

  function init(onChange) {
    changeHandler = onChange || changeHandler;

    $("addExperience").addEventListener("click", function () { addCard(els.experienceList, els.experienceTemplate); notifyChange(); });
    $("addEducation").addEventListener("click", function () { addCard(els.educationList, els.educationTemplate); notifyChange(); });
    $("addProject").addEventListener("click", function () { addCard(els.projectsList, els.projectTemplate); notifyChange(); });
    $("addExtra").addEventListener("click", function () {
      const card = addCard(els.extraList, els.extraTemplate);
      card.dataset.type = "CUSTOM";
      notifyChange();
    });

    els.usePhoto.addEventListener("change", function () {
      if (els.usePhoto.checked) {
        els.photoUploadArea.classList.remove("hidden");
      } else {
        setPhoto(null, null);
      }
      notifyChange();
    });
    els.photoInput.addEventListener("change", function (event) {
      const file = event.target.files[0];
      if (!file) return;
      if (file.size > 4 * 1024 * 1024) {
        alert("Please choose a photo smaller than 4 MB.");
        els.photoInput.value = "";
        return;
      }
      const reader = new FileReader();
      reader.onload = function (e) {
        const dataUrl = e.target.result;
        photoMimeType = dataUrl.substring(5, dataUrl.indexOf(";"));
        photoData = dataUrl.substring(dataUrl.indexOf(",") + 1);
        els.photoPreviewImg.src = dataUrl;
        els.photoPreview.classList.remove("hidden");
        notifyChange();
      };
      reader.readAsDataURL(file);
    });
    els.removePhoto.addEventListener("click", function () { setPhoto(null, null); els.usePhoto.checked = true; els.photoUploadArea.classList.remove("hidden"); notifyChange(); });

    // Any typing in the form marks the CV as having unsaved changes.
    els.form.addEventListener("input", notifyChange);
    els.form.addEventListener("submit", function (e) { e.preventDefault(); });
  }

  return {
    init: init,
    renderThemes: renderThemes,
    showThemeError: showThemeError,
    load: load,
    reset: reset,
    getDocument: getDocument,
    getTheme: function () { return selectedTheme; },
    setTheme: setTheme,
    showPreview: function (html) {
      els.previewFrame.innerHTML = "";
      const iframe = document.createElement("iframe");
      iframe.setAttribute("sandbox", "");   // preview is display-only: no scripts
      iframe.srcdoc = html;
      els.previewFrame.appendChild(iframe);
    },
  };
})();
