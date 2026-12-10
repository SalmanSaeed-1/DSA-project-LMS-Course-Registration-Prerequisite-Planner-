#ifndef THEME_H
#define THEME_H

class QApplication;

namespace gui {

// One look for the whole program: the Fusion style, a light palette and a
// style sheet. Widgets pick a variant with a property, for example
//   button->setProperty("kind", "primary")   filled blue main action
//   button->setProperty("kind", "danger")    red, for drop / delete
//   label->setProperty("role", "hint")       blue "how to use" box
//   label->setProperty("tone", "good")       green / "bad" red / "warn" amber
//                                            / "info" blue message box
void applyTheme(QApplication& app);

}  // namespace gui

#endif // THEME_H
