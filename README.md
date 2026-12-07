# CV Builder — accounts, saved CVs, upload & dark mode

A CV / resume builder with a **C++17 backend** and a **plain HTML + CSS + JavaScript frontend**.
The two halves are completely independent: the backend is a standalone JSON API
(no third-party libraries), the frontend is static files that talk to it **only through JSON over HTTP**.

## Features

- **Sign up / log in / log out** — passwords are salted and stretched (20 000 × SHA-256), never stored in plain text.
- **Your CVs live in your account** — every CV you save is stored on the server in your account.
  Log out, close the browser, turn the computer off, come back later: log in and all your CVs are there.
  (A saved session token also keeps you logged in until you press *Log out*, or for 30 days.)
- **Edit saved CVs** — open any CV from *My CVs*, change it, press *Save* (or `Ctrl+S`). Also: *Duplicate* and *Delete*.
- **Upload your own CV** and edit it:
  - a `.json` CV (exported from this app via *Download JSON backup*), or
  - a plain-text / Markdown CV (`.txt`, `.md`) with headings such as *Summary, Experience, Education, Skills, Projects, Certifications, Languages*.
  The backend parses it into the editor; you fix whatever you want and save it into your account.
  (PDF/Word files cannot be read without third-party libraries — the app tells you so.)
- **Light mode / dark mode** — toggle in the header. Saved in the browser *and* in your account, so it follows you when you log in elsewhere.
- Three CV themes (Classic, Modern, Elegant), live preview, export to **HTML**, **PDF** and **JSON**.
- All saved data is stored as **JSON files** (see *Data storage*).

## Design patterns

| Pattern | Where | Purpose |
|---|---|---|
| **Builder** | `DocumentBuilder` | Fluent, step-by-step construction of a `Document` (`withName().withContact().addExperience()...build()`). Used by the CV importer so a text file becomes a valid document. |
| **Factory** | `TemplateFactory` | Creates the `Template` for a theme id (`classic`, `modern`, `elegant`). |
| **Factory** | `RenderStrategyFactory` | Creates the `RenderStrategy` for a format id (`html`, `pdf`, `json`). |
| **Factory** | `SectionFactory` | Creates correctly titled/ordered `Section` objects for each `SectionType`. |
| Strategy | `RenderStrategy` → `HTMLRenderStrategy`, `PDFRenderStrategy`, `JSONRenderStrategy` | Interchangeable output formats. |
| Template Method | `Template` → `Classic/Modern/ElegantTemplate` | Fixed export algorithm, varying styles. |
| Facade / Controller | `ApiController` | Single entry point: routes HTTP → services → JSON. |
| Repository | `UserRepository`, `CVRepository`, `SessionStore` | Persistence behind small interfaces (JSON files). |

## Architecture

```
frontend/  (HTML, CSS, JS — static files)        backend/  (C++17 only)
  index.html                                       main.cpp
  css/app.css   (light + dark variables)           include/  src/
  js/config.js  API base URL                         ApiController   routes + JSON responses
  js/api.js     JSON client + session token          AuthService     sign up / login / sessions
  js/appearance.js  light/dark mode                  CVLibraryService  per-account CV CRUD
  js/editor.js  form <-> JSON document               CVImporter      uploaded file -> Document (uses Builder)
  js/app.js     login, dashboard, editor flow        CVService       render/export (Factories + Strategy)
            │                                          Json, Crypto, JsonFile, HttpServer ...
            └──────────── JSON over HTTP ───────────►
```

## Build & run

Requires a C++17 compiler with `<filesystem>` support (g++ ≥ 8, clang++ ≥ 7, MinGW-w64 GCC ≥ 8) and `make`.

```bash
make                         # builds ./cv_builder   (Windows MinGW: mingw32-make)
./cv_builder --server        # API on http://localhost:8080, data in ./data
./cv_builder --server 9000 --data /path/to/data    # custom port / data folder
./cv_builder                 # original interactive command-line mode (still available)
```

Then open the frontend — either double-click `frontend/index.html`, or serve the folder:

```bash
cd frontend && python -m http.server 8000      # open http://localhost:8000
```

If the backend runs on another host/port, change `API_BASE_URL` in `frontend/js/config.js`.

> The prebuilt `cv_builder.exe` from the previous version was removed because it contains the old
> backend (no accounts). Run `mingw32-make` to build a new one.

## Data storage (JSON)

```
data/
├── users.json          accounts: id, username, email, salt, passwordHash, appearance
├── sessions.json       login sessions (only a SHA-256 hash of each token is stored)
└── cvs/<userId>.json   that user's saved CVs: { "cvs": [ { id, title, theme, createdAt, updatedAt, document } ] }
```

Files are written atomically (temp file + rename), so a power-off cannot leave a half-written file.
Back up the `data/` folder to back up everything.

## JSON API

| Method & path | Auth | Description |
|---|---|---|
| `GET /api/health` | – | liveness check |
| `GET /api/themes` | – | available CV themes |
| `POST /api/preview` | – | `{document, theme}` → `{html}` |
| `POST /api/export` | – | `{document, theme, format: html\|pdf\|json}` → file content |
| `POST /api/auth/signup` | – | `{username, email, password, appearance}` → `{token, user}` |
| `POST /api/auth/login` | – | `{identifier (username or email), password}` → `{token, user}` |
| `POST /api/auth/logout` | ✔ | revokes the token |
| `GET /api/auth/me` | ✔ | current user |
| `PUT /api/me/preferences` | ✔ | `{appearance: "light"\|"dark"}` |
| `GET /api/cvs` | ✔ | list saved CVs (summaries) |
| `POST /api/cvs` | ✔ | `{title, theme, document}` → create |
| `GET /api/cvs/{id}` | ✔ | full CV |
| `PUT /api/cvs/{id}` | ✔ | update (edit) |
| `DELETE /api/cvs/{id}` | ✔ | delete |
| `POST /api/cvs/import` | ✔ | `{filename, content}` → parsed `{document}` |

Authenticated calls send `Authorization: Bearer <token>`.

## Security notes

- Passwords: per-user random salt + 20 000 rounds of SHA-256, constant-time comparison; login is rate-limited
  (5 failures / 5 min per account name); the same error message is shown for unknown user and wrong password.
- Every CV is checked against the logged-in user's id on the server; a user can never read another user's files.
- The frontend renders all user data with `textContent` (no HTML injection) and previews CVs in a sandboxed iframe.
- This is a course-project server: plain HTTP, single-threaded. For a real deployment put it behind an HTTPS
  reverse proxy, and consider a dedicated password hash (bcrypt/argon2) and a restricted CORS origin.
