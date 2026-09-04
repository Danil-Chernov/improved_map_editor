# Agent instructions — prebuild_map_editor

Qt Widgets (C++) port of the MATLAB Rise of Legends prebuild map / landscape editors.

User-facing UI strings may be Russian (Linguist: `prebuild_map_editor_ru_RU.ts`). All **source comments and Doxygen** are **English**.

---

## GUI: `.ui` files are the source of truth, Designer is the review tool

The UI lives entirely in **`.ui` XML** (Qt Designer's file format). Do not invent a parallel layout in C++ (`move()`, `setGeometry()`, nested `QVBoxLayout` built up in constructors) unless a widget cannot exist in Designer (custom `QWidget` subclasses, `QGraphicsView` scene code, runtime-only items). This holds regardless of who last edited the `.ui` file — the point is that the interface stays visually inspectable and editable in Qt Designer at all times, never only reconstructable by reading C++.

### What the agent must do

1. **The agent edits `mainwindow.ui` (and any future `.ui` file) directly** — adding widgets, layouts, and properties as mechanical XML changes — rather than waiting for the user to add them by hand in Designer first.
2. **After editing, report exactly what was added**: parent widget, new widget class + **objectName**, layout, default property values, and which signals get wired in C++. The user reviews and adjusts the result visually in Qt Designer — spacing, sizes, wording, ordering are still theirs to tune.
3. **Do not** replace a hand-tuned `.ui` with a from-scratch rewrite; extend the existing tree in place.
4. If a piece of UI genuinely cannot be expressed in `.ui` XML (a custom-drawn scene, a runtime-generated list of rows), say so explicitly instead of silently reaching for procedural C++ construction.

### Naming and wiring

- Give every new widget a stable **objectName** (`mapView`, `btnExportMap`, `chkSymmetryX`) before using it in code.
- Prefer auto-connect slots: `on_<objectName>_<signal>` in the window class (e.g. `on_btnExportMap_clicked()`).
- Custom widgets: promote in the `.ui` (`<customwidgets>` block, base class `QWidget`/`QGraphicsView`/etc.); implement the class in its own `.h`/`.cpp`. Do not draw the whole editor inside `MainWindow` with raw painters unless there is no other option.
- Logic stays in C++ (model, export, symmetry). `.ui` is structure and widgets only — no business logic in slot bodies beyond calling into `core/`.

### Batching

Add one coherent screen/feature's worth of widgets per turn (e.g. "symmetry tab controls", not "every tab in the app"), and list the additions in the same message so the user can catch anything they'd rather have laid out differently before more C++ is wired against it.

---

## C++ code style: K&R (classic)

Brace placement follows **classic K&R** (Kernighan & Ritchie / many C codebases):

| Construct | Opening `{` |
|-----------|-------------|
| Functions, methods, constructors, destructors | **Next line** |
| Classes, structs, enums, namespaces | **Next line** |
| `if` / `else` / `for` / `while` / `do` / `switch` / `try` | **Same line** |

Always use braces for `if` / `else` / `for` / `while`, even for a single statement.

Indentation: **4 spaces**, no tabs. Max line length: **100** characters when practical; break after operators or commas.

Pointers/references: `Type *name`, `Type &name` (space before `*`/`&`).

### Examples

```cpp
class MapDocument
{
public:
    explicit MapDocument(QObject *parent = nullptr);

    bool load(const QString &path);
};

bool MapDocument::load(const QString &path)
{
    if (path.isEmpty()) {
        return false;
    }

    for (int i = 0; i < m_points.size(); ++i) {
        process(m_points.at(i));
    }

    return true;
}
```

```cpp
// Wrong: 1TBS / Allman mixed incorrectly
void Foo::bar() {
    if (x)
        return;
}
```

### Other conventions

- Names: types `PascalCase`; functions/methods and members `camelCase`; members prefixed with `m_` (`m_mapSize`). Enums: `PascalCase` enumerator names.
- Qt: `Q_OBJECT` where signals/slots are used; include order — corresponding header, then Qt, then project, then STL.
- No `using namespace` in headers.
- MATLAB port: extract **model** (points, symmetry, XML/MAP/TGA) from UI; do not keep one 6000-line `MainWindow`.

---

## Doxygen (English only)

Document **every** public class, enum, free function, and every public/protected method. Document non-obvious private helpers. File-level `@file` on each `.h` and `.cpp`.

Use `/** ... */` (not `///` as the default). Commands: `@brief`, `@param`, `@return`, `@retval`, `@throw`, `@see`, `@note`.

Every `@param` **must** include a direction: `@param[in]`, `@param[out]`, or `@param[in,out]`. Never write a bare `@param name`. Use `[in]` for read-only arguments, `[out]` for values written by the function, `[in,out]` when the callee both reads and writes the argument.

```cpp
/**
 * @file mapdocument.h
 * @brief In-memory prebuild map (buildings, resources, placement rules).
 */

/**
 * @brief Loads a Rise of Legends `.map` file.
 * @param[in] path Absolute or project-relative path to the map file.
 * @return true if the file was parsed and applied to this document.
 * @retval false if the path is empty, the file cannot be read, or the format is invalid.
 */
bool load(const QString &path);

/**
 * @brief Writes the current map into an existing buffer.
 * @param[in,out] xml Buffer that already holds a header; the map body is appended.
 * @param[out] errorMessage Human-readable error text; empty on success.
 */
void appendMapXml(QString &xml, QString &errorMessage);
```

Do not duplicate the method name in `@brief`. Write what it **does**, not "This function loads...".

---

## Porting notes

- Sources of truth for behavior: `improved_map_editor.m`, `improved_landscape_editor.m`.
- Do not commit `build/`, Qt Creator `*.user` files, or generated `ui_*.h` / `moc_*.cpp` if they appear outside the build tree.
- Do not add markdown/docs the user did not ask for, besides this file.
