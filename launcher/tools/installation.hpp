#pragma once
#include <QtCore>

static QString readText(const QString &file, int count = 4096) {
  QFile f(file);
  return f.open(QIODevice::ReadOnly)
             ? QString::fromUtf8(f.read(count)).trimmed()
             : QString();
}
static bool present(QString name) {
  QFileInfo f(name);
  return f.isFile() && f.isReadable() && f.size() > 0;
}
static bool prepared() {
  return readText("game/project.toml").contains("disc_id = \"ULUS10083\"") &&
         present("game/disc/PSP_GAME/USRDIR/asto.dat") &&
         present("game/original/disc.iso");
}
#ifdef Q_OS_WIN
static const QString gamePath = "../astonishia.exe";
#else
static const QString gamePath = "../astonishia";
#endif
static bool ready() {
  return prepared() && readText("complete") == "ULUS10083" &&
         present(gamePath) && QFileInfo(gamePath).isExecutable() &&
         QFileInfo("guest_image.bin").size() == 4546752 &&
         QFileInfo("relocations.bin").size() == 180112;
}
