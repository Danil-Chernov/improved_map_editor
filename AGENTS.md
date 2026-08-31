# Agent instructions — prebuild_map_editor

Qt Widgets (C++) port of the MATLAB Rise of Legends prebuild map / landscape editors.

User-facing UI strings may be Russian (Linguist: `prebuild_map_editor_ru_RU.ts`). All **source comments and Doxygen** are **English**.

---

## GUI: Qt Designer first

The user owns the look of the UI and builds it in **Qt Designer** (`.ui` files). Do not invent a parallel layout in C++ (`move()`, `setGeometry()`, nested `QVBoxLayout` in constructors) unless a widget cannot exist in Designer (custom `QWidget` subclasses, `QGraphicsView` scene code, runtime-only items).

### What the agent must do

1. **Describe Designer steps** in the chat: which `.ui` file, parent widget, widget class, **objectName**, layout, signals to connect. Be specific enough that the user can reproduce the layout without guessing.
2. **Prefer letting the user apply those steps** so they control spacing, docks, and visual polish.
3. **If the agent can edit `.ui` XML reliably** (small, mechanical changes: add a named widget, set a property, wrap in a layout that already exists), it may do so **and still list the equivalent Designer actions** so the user can verify in Designer.
4. **Do not** replace a hand-tuned `.ui` with a from-scratch rewrite unless the user asked for that.

### Naming and wiring

- Set a stable **objectName** in Designer (`mapView`, `btnExportMap`, `chkSymmetryX`). Use these names in code.
- Prefer auto-connect slots: `on_<objectName>_<signal>` in the window class (e.g. `on_btnExportMap_clicked()`).
- Custom widgets: promote in Designer (`QWidget` → `MapCanvas`); implement the class in its own `.h`/`.cpp`. Do not draw the whole editor inside `MainWindow` with raw painters unless there is no other option.
- Logic stays in C++ (model, export, symmetry). `.ui` is structure and widgets only.

### Split workflow (shell vs fill)

The user often has **Qt Designer / Qt Creator open in parallel**. Default split:

1. **User** builds **large interface shells** in Designer: windows, docks, splitters, tab widgets, empty tab pages, placeholder widgets, menus. They own spacing, sizes, and visual hierarchy.
2. **Agent** waits until the shell exists (or the user says a form is ready), then **fills C++**: model, slots, promote-to-custom-widget, scene/canvas code, export. The agent does **not** pre-populate every leaf control in `.ui` unless the user asked for that batch.
3. **Leaf widgets** (buttons, checkboxes, lists on a single tab) are requested in **small batches**. The user adds them in Designer; the agent wires `on_<objectName>_<signal>` afterwards.

When starting a new screen, the agent first lists only the **shell** (parents, layouts, `objectName`s of containers). Fine-grained controls come in a follow-up after the user confirms the shell.

If a control is missing, **stop and tell the user exactly what to add in Designer**. Do not stub a fake button in code that is invisible in the form. Do not fill an empty tab with C++-created widgets just to "move faster".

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
