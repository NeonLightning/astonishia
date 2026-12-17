// Compile only in the disposable tree created by test-launcher-options.sh.
#define main launcherMain
#include "../launcher/tools/launcher.cpp"
#undef main
#include <cassert>
#include "test-launcher-navigation.hpp"

static QPushButton *button(const QString &label) {
  for (auto *b :
       QApplication::activeModalWidget()->findChildren<QPushButton *>())
    if (b->text().remove('&') == label)
      return b;
  qFatal("Missing button");
}
int main(int argc, char **argv) {
  if (argc == 2 && !strcmp(argv[1], "--navigation")) {
    if (!QDir::current().dirName().startsWith("options.")) return 2;
    qAddPreRoutine(navigationTest);
    return launcherMain(argc,argv);
  }
  QApplication app(argc, argv);
  if (!QDir::current().dirName().startsWith("options.") ||
      !QDir::setCurrent(".support"))
    qFatal("Run from the disposable test folder");
  QWidget window;
  styleLauncher(window);
  QSettings prefs("launcher.ini", QSettings::IniFormat);
  QTimer::singleShot(100, [] {
    auto dlg = QApplication::activeModalWidget();
    if (dlg->findChildren<QComboBox *>().size() != 3) qFatal("Expected scaling, filter and map zoom");
    for (auto *c : dlg->findChildren<QComboBox *>())
      c->setCurrentIndex(c->objectName() == "mapZoom" ? c->findData(25)
                                                       : c->count() == 7 ? 5 : 1);
    dlg->findChild<QSlider *>()->setValue(6);
    dlg->grab().save("../graphics.png");
    dlg->findChild<QTabWidget *>()->setCurrentIndex(1);
    for (auto *c : dlg->findChildren<QCheckBox *>())
      c->setChecked(true);
    dlg->grab().save("../options.png");
    dlg->findChild<QTabWidget *>()->setCurrentIndex(2);
    dlg->grab().save("../cheats.png");
    button("Apply")->click();
  });
  settings(&window, prefs);
  QTimer::singleShot(50, [] {
    QApplication::activeModalWidget()->findChild<QSlider *>()->setValue(1);
    auto zoom = QApplication::activeModalWidget()->findChild<QComboBox *>("mapZoom");
    assert(zoom && zoom->currentData().toInt() == 25);
    zoom->setCurrentIndex(0);
    button("Cancel")->click();
  });
  settings(&window, prefs);
  assert(readText("game/map-zoom.txt") == "25");
  assert(readText("game/smoothing-percent.txt") == "60");
  assert(latestState().endsWith("/slot1.rgs"));
  QString chosen;
  QTimer::singleShot(100, [] {
    auto dlg = QApplication::activeModalWidget();
    dlg->grab().save("../states.png");
    for (auto name : {"Town", "Village"}) {
      QTimer::singleShot(50, [name] {
        auto d =
            qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
        assert(d);
        d->setTextValue(name);
        d->accept();
      });
      button(QString(name) == "Town" ? "Save a Copy…" : "Rename…")->click();
      assert(QFile::exists(QString("game/states/") + name + ".rgs.bmp"));
    }
    button("Load State")->click();
  });
  browseStates(&window, [&](QString s) { chosen = s; });
  assert(chosen.endsWith("/Village.rgs"));
  QTimer::singleShot(100, [] {
    QTimer::singleShot(50, [] {
      auto d = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      assert(d && d->defaultButton() == d->button(QMessageBox::Cancel));
      d->button(QMessageBox::Yes)->click();
    });
    button("Delete…")->click();
    button("New Game")->click();
  });
  browseStates(&window, [&](QString s) { chosen = s; });
  assert(chosen.isEmpty() && !QFile::exists("game/states/Village.rgs") &&
         !QFile::exists("game/states/Village.rgs.bmp"));
  assert(latestState().endsWith("/slot1.rgs"));
  // Start below maximum so the test proves the two refill hooks run.
  QFile state(latestState());
  assert(state.open(QIODevice::ReadWrite));
  auto data = state.readAll();
  for (int address : {0x42c29c, 0x42c2a0})
    qToLittleEndian<quint32>(1, data.data() + 60 + address);
  quint64 hash = 0xcbf29ce484222325ULL;
  for (int i = 32; i < data.size(); ++i)
    hash = (hash ^ quint8(data[i])) * 0x100000001b3ULL;
  qToLittleEndian(hash, data.data() + 24);
  assert(state.seek(0) && state.write(data) == data.size());
}
