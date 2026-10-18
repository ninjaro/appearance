Shared UI
=========

Shared UI holds the small Qt desktop presentation primitives that more than one
application already repeated. It is a utility library, not a framework: it owns
no windows, widgets, settings, presets or application structure, and it ships
no fonts, colours or style sheets of its own.

Contents
--------

``shared_ui/qt/fonts.hpp``
    ``register_fonts`` adds client-supplied font files (asset paths or Qt
    resources) to the application font database, once per path; empty,
    missing or unreadable paths are skipped. ``first_family`` returns the first
    wanted family the database knows, compared case-insensitively, or the
    platform's general/fixed family. Font database calls belong to the GUI
    thread after the application object exists.

``shared_ui/qt/style_sheet.hpp``
    ``apply_style_tokens`` fills ``$name$`` placeholders of a Qt style-sheet
    template in one pass. Replacement values are not scanned again, a token
    cannot consume a longer one that shares its prefix, and unknown
    placeholders stay as written, so declaration order never matters.
    ``mix_colors`` blends two colours channel-wise and ``css_rgba`` formats a
    colour with an alpha for style sheets.

``shared_ui/qt/icons.hpp``
    ``themed_icon`` returns the first candidate found in the desktop icon
    theme, else a standard pixmap of the application style. Android builds
    skip theme lookup by design.

Boundary
--------

Clients keep their palettes, materials, component choices, saved presentation
preferences, bundled font files and licences. A function belongs here only
after at least two applications use it with the same semantics; code that one
application needs stays in that application.

Packaging
---------

The installed ``shared_ui`` package exports ``shared_ui::qt__qt``, a static
library linking Qt Core, Gui and Widgets. The QtTest target is separate and is
not required by consumers. Package configuration is generated from the authored
artifact manifest.
