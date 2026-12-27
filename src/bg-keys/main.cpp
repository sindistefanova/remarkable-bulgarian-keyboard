// bg-keys: Bulgarian typing on Bluetooth / USB / Type Folio keyboards for xochitl (xovi extension).
// Ctrl+Space switches between English and Bulgarian. Layout is read from
// /home/root/.config/bg-keys/layout: "traditional" (default, ЯВЕРТЪ), "phonetic" (new, ЧШЕРТЪ) or "bds".
// Key translation logic adapted from rmpp-lang (GPL-3.0) by lorancecall.
#include <QtCore/QCoreApplication>
#include <QtCore/QObject>
#include <QtGui/QGuiApplication>
#include <QtGui/QKeyEvent>
#include <QtGui/QInputMethod>
#include <cstdio>
#include <cstring>
#include <cstdarg>

#include "keymaps.h"

extern "C" {
#include "xovi.h"
}

namespace {

const KeyEntry *g_keys = k_traditional;
const KeyEntry *g_altgr = k_traditional_altgr;
bool g_bulgarian = false;
bool g_installed = false;
bool g_debug = false;
bool g_afterAccent = false;   // just typed ш/щ from an accent key; the accent may still echo back

FILE *g_log = nullptr;   // /home/root/.config/bg-keys/log.txt while debug is on

void logf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void logf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char line[512];
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    fprintf(stderr, "[bg-keys] %s\n", line);
    fflush(stderr);
    if (g_log) { fprintf(g_log, "%s\n", line); fflush(g_log); }
}
void logMsg(const char *msg) { logf("%s", msg); }

void loadLayout() {
    char name[32] = "traditional";
    if (FILE *f = fopen("/home/root/.config/bg-keys/layout", "r")) {
        char buf[32] = {0};
        if (fgets(buf, sizeof buf, f)) {
            buf[strcspn(buf, " \t\r\n")] = 0;
            if (buf[0]) strcpy(name, buf);
        }
        fclose(f);
    }
    if (!strcmp(name, "phonetic")) { g_keys = k_phonetic; g_altgr = k_phonetic_altgr; }
    else if (!strcmp(name, "bds")) { g_keys = k_bds; g_altgr = k_bds_altgr; }
    else { g_keys = k_traditional; g_altgr = k_traditional_altgr; strcpy(name, "traditional"); }
    logf("layout: %s", name);
    if (FILE *d = fopen("/home/root/.config/bg-keys/debug", "r")) {
        fclose(d);
        g_debug = true;
        g_log = fopen("/home/root/.config/bg-keys/log.txt", "a");
        logMsg("debug logging on");
    }
}

// The key on a US keyboard, unshifted, for a Qt key code; 0 if none.
char baseKey(int key) {
    if (key >= Qt::Key_A && key <= Qt::Key_Z) return char('a' + (key - Qt::Key_A));
    switch (key) {
    case Qt::Key_BraceLeft: return '[';   case Qt::Key_BraceRight: return ']';
    case Qt::Key_Colon: return ';';       case Qt::Key_QuoteDbl: return '\'';
    case Qt::Key_Less: return ',';        case Qt::Key_Greater: return '.';
    case Qt::Key_Question: return '/';    case Qt::Key_Underscore: return '-';
    case Qt::Key_Plus: return '=';        case Qt::Key_Bar: return '\\';
    case Qt::Key_AsciiTilde: return '`';  case Qt::Key_Exclam: return '1';
    case Qt::Key_At: return '2';          case Qt::Key_NumberSign: return '3';
    case Qt::Key_Dollar: return '4';      case Qt::Key_Percent: return '5';
    case Qt::Key_AsciiCircum: return '6'; case Qt::Key_Ampersand: return '7';
    case Qt::Key_Asterisk: return '8';    case Qt::Key_ParenLeft: return '9';
    case Qt::Key_ParenRight: return '0';
    default: break;
    }
    if (key > 0x20 && key < 0x7f) return char(key);
    return 0;
}

// US key at each Linux evdev key code (physical position), so keys work whatever layout the tablet assumes.
char evdevToBase(unsigned code) {
    static const char row[] = {
        0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 0, 0,      // 0-15
        'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', 0, 0,             // 16-29
        'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',       // 30-43
        'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/'};                            // 44-53
    if (code < sizeof row) return row[code];
    if (code == 86) return '\\';   // extra key next to left Shift on ISO keyboards
    return 0;
}
unsigned letterEvdev(char c) {
    static const unsigned codes[26] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50,
                                       49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
    return (c >= 'a' && c <= 'z') ? codes[c - 'a'] : 0;
}
int g_scanOffset = -1;   // scan code minus evdev code; learned from letter keys (0 or 8), -1 until known

const char16_t *lookup(char base, bool shift, bool altgr) {
    for (const KeyEntry *e = altgr ? g_altgr : g_keys; e->base; ++e)
        if (e->base == base) return shift ? e->hi : e->lo;
    return nullptr;
}

// Accent keys at the [ and ] positions: the accent they produce -> (US key, shifted).
bool accentKey(char16_t u, char *base, bool *shift) {
    switch (u) {
    case 0x00b4: *base = '['; *shift = false; return true;   // ´
    case 0x0060: *base = '['; *shift = true; return true;    // `
    case 0x00a8: *base = ']'; *shift = false; return true;   // ¨
    case 0x005e: *base = ']'; *shift = true; return true;    // ^
    default: return false;
    }
}

class BgFilter : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override {
        if (obj != QGuiApplication::focusObject()) return false;
        if (g_debug && ev->type() == QEvent::KeyPress) {
            auto *k = static_cast<QKeyEvent *>(ev);
            const QString t = k->text();
            logf("key=0x%x text=%s (U+%04x) mods=0x%x scan=%u vk=0x%x bg=%d obj=%s",
                    k->key(), t.toUtf8().constData(), t.isEmpty() ? 0 : t.at(0).unicode(),
                    unsigned(k->modifiers()), k->nativeScanCode(), k->nativeVirtualKey(), int(g_bulgarian),
                    obj->metaObject()->className());
        }
        if (g_debug && ev->type() == QEvent::InputMethod) {
            const QString c = static_cast<QInputMethodEvent *>(ev)->commitString();
            const QString pre = static_cast<QInputMethodEvent *>(ev)->preeditString();
            logf("im commit=%s (U+%04x) preedit=%s (U+%04x) bg=%d", c.toUtf8().constData(),
                 c.isEmpty() ? 0 : c.at(0).unicode(), pre.toUtf8().constData(), pre.isEmpty() ? 0 : pre.at(0).unicode(),
                 int(g_bulgarian));
        }

        if (ev->type() == QEvent::KeyPress) {
            auto *k = static_cast<QKeyEvent *>(ev);
            const auto mods = k->modifiers() & ~(Qt::ShiftModifier | Qt::KeypadModifier);

            // Ctrl+Space: switch language.
            if (k->key() == Qt::Key_Space && mods == Qt::ControlModifier) {
                if (!k->isAutoRepeat()) {
                    g_bulgarian = !g_bulgarian;
                    logMsg(g_bulgarian ? "Bulgarian" : "English");
                }
                return true;
            }
            if (!g_bulgarian) return false;

            const bool altgr = mods == (Qt::ControlModifier | Qt::AltModifier) || mods == Qt::GroupSwitchModifier;
            if (mods != Qt::NoModifier && !altgr) return false;   // keep shortcuts like Ctrl+B working
            // Learn how scan codes relate to key positions from letters, which every keyboard sends plainly.
            const unsigned scan = k->nativeScanCode();
            if (g_scanOffset < 0 && scan && k->key() >= Qt::Key_A && k->key() <= Qt::Key_Z) {
                const int off = int(scan) - int(letterEvdev(char('a' + (k->key() - Qt::Key_A))));
                if (off == 0 || off == 8) { g_scanOffset = off; logf("scan offset %d", off); }
            }
            char base = 0;
            if (g_scanOffset >= 0 && scan >= unsigned(g_scanOffset)) base = evdevToBase(scan - unsigned(g_scanOffset));
            if (!base) base = baseKey(k->key());
            if (!base) return false;
            bool shift = k->modifiers() & Qt::ShiftModifier;
            if (base >= 'a' && base <= 'z' && !k->text().isEmpty() && k->text().at(0).isLetter())
                shift = k->text().at(0).isUpper();   // follows Caps Lock too
            if (g_debug) logf("-> base '%c' shift=%d", base, int(shift));
            g_afterAccent = false;
            const char16_t *out = lookup(base, shift, altgr);
            if (!out) return false;

            QInputMethodEvent im;
            im.setCommitString(QString::fromUtf16(out));
            QCoreApplication::sendEvent(obj, &im);
            return true;
        }

        if (ev->type() == QEvent::InputMethod && g_bulgarian) {
            // The Type Folio can deliver letters as one-character input-method commits.
            auto *e = static_cast<QInputMethodEvent *>(ev);
            const QString c = e->commitString();
            // Accent ("dead") keys: the tablet treats the keys at [ and ] as accents (´ and ¨). The accent first
            // arrives as pending text; type ш / щ right away and clear the pending accent so the next letter is not
            // combined with it.
            const QString pre = e->preeditString();
            char ab = 0;
            bool ashift = false;
            if (c.isEmpty() && pre.size() == 1 && accentKey(pre.at(0).unicode(), &ab, &ashift)) {
                if (const char16_t *out = lookup(ab, ashift, false)) {
                    g_afterAccent = true;
                    if (QInputMethod *m = QGuiApplication::inputMethod()) m->reset();
                    QInputMethodEvent im;
                    im.setCommitString(QString::fromUtf16(out));
                    QCoreApplication::sendEvent(obj, &im);
                    if (g_debug) logMsg("-> accent key typed");
                }
                return true;
            }
            if (c.isEmpty() && e->replacementLength() == 0) return true;   // hide other pending text
            if (g_afterAccent && c.size() == 1) {
                // The tablet kept the accent anyway: drop its echo, or undo an accented letter (ä -> а).
                g_afterAccent = false;
                const char16_t u = c.at(0).unicode();
                if (accentKey(u, &ab, &ashift) || u == 0x0385 || u == 0x02dd) { if (g_debug) logMsg("-> accent echo dropped"); return true; }
                const QString d = QChar::decomposition(u);
                if (!d.isEmpty() && d.at(0).unicode() < 0x80 && d.at(0).isLetter()) {
                    const QChar b = d.at(0);
                    if (const char16_t *out = lookup(char(b.toLower().unicode()), b.isUpper(), false)) {
                        e->setCommitString(QString::fromUtf16(out));
                        if (g_debug) logMsg("-> accented letter undone");
                    }
                }
                return false;
            }
            if (c.size() != 1 || !e->preeditString().isEmpty() || e->replacementLength() != 0) return false;
            const char16_t u = c.at(0).unicode();
            if (u > 0x7f || u <= 0x20) return false;
            const bool upper = u >= u'A' && u <= u'Z';
            const char base = upper ? char(u - u'A' + u'a') : char(u);
            const char16_t *out = lookup(base, upper, false);
            if (out) e->setCommitString(QString::fromUtf16(out));
        }
        return false;
    }
};

} // namespace

// Runs when xochitl starts its event loop: the application object exists by then.
extern "C" int override$_ZN16QCoreApplication4execEv() {
    if (!g_installed && QCoreApplication::instance()) {
        g_installed = true;
        loadLayout();
        QCoreApplication::instance()->installEventFilter(new BgFilter(QCoreApplication::instance()));
        logMsg("installed, Ctrl+Space switches English/Bulgarian");
    }
    auto real = reinterpret_cast<int (*)()>(reinterpret_cast<void *>($_ZN16QCoreApplication4execEv));
    return real();
}
