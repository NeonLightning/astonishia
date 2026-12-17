#include "cso.hpp"
#include "installation.hpp"
#include "managed.hpp"
#include <QtCore>
#include <cstdio>
#include <deque>
#include <memory>

static void info(QString line) {
  fprintf(stderr, "%s\n", line.toUtf8().constData());
  fflush(stderr);
}
static void require(bool ok, QString reason) {
  if (!ok)
    throw std::runtime_error(reason.toStdString());
}
static QByteArray read(QString name) {
  QFile f(name);
  require(f.open(QIODevice::ReadOnly), "Cannot read " + name);
  return f.readAll();
}
static void save(QString name, QByteArray data) {
  QSaveFile f(name);
  require(f.open(QIODevice::WriteOnly) && f.write(data) == data.size() &&
              f.commit(),
          "Cannot write " + name);
}
static void finish(QProcess &p) {
  bool done = p.waitForFinished(-1);
  auto log = p.readAll();
  if (!log.isEmpty())
    info(QString::fromLocal8Bit(log));
  require(done && p.exitStatus() == QProcess::NormalExit && !p.exitCode(),
          p.program() + " failed: " + p.errorString());
}
int main(int argc, char **argv) try {
  QCoreApplication app(argc, argv);

  const auto args = app.arguments().mid(1);
  // Skip Easy Setup starts the manifest program without arguments.
  if (args.isEmpty()) {
    QProcess launcher;
    launcher.setProcessChannelMode(QProcess::ForwardedChannels);
    launcher.start(app.applicationDirPath() + "/Astonishia Launcher.exe", QStringList{});
    require(launcher.waitForFinished(-1) && launcher.exitStatus() == QProcess::NormalExit,
            "Cannot run Astonishia Launcher.exe");
    return launcher.exitCode();
  }
  const auto mode = args.value(0);
  if (mode == "--prepare" || mode == "--play")
    return managedLaunch(args);
  const bool managed = mode == "--managed-build";
  require((managed || mode == "--build") && args.size() <= 2,
          "Use Astonishia Launcher for setup, or --prepare / --play with "
          "RecompLauncher.");
  const QString root = app.applicationDirPath();
  const QString kit = root + "/.support";
  const QString data = managed
                           ? QDir::fromNativeSeparators(
                                 qEnvironmentVariable("RECOMPLAUNCHER_DATA"))
                           : root;
  QString input = args.value(1);
  if (!input.isEmpty())
    input = QFileInfo(input).absoluteFilePath();
  require(!data.isEmpty() && QDir::isAbsolutePath(data) &&
              QDir::setCurrent(data + "/.support"),
          "Missing setup directory");
  QLockFile lock("build.lock");
  require(lock.tryLock(), "Another build is running");
  auto path = [&](const QString &p) {
    return QDir::toNativeSeparators(kit + "/" + p);
  };
  const auto version = read(path("payload-id"));
  const QString retained = "game/original/disc.iso";
  if (input.isEmpty())
    input = QFileInfo(retained).absoluteFilePath();
  auto valid = [](const QString &name) {
    QFile iso(name);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return iso.open(QIODevice::ReadOnly) && iso.size() == 115539968 &&
           hash.addData(&iso) &&
           hash.result().toHex() == "7e79576f1e6c4194cacf42ec64e629bd981113ef5c0f79b96b2a1cd03ff16543";
  };
  QTemporaryFile expanded(QDir::currentPath() + "/disc-XXXXXX.iso");
  if (input.endsWith(".cso", Qt::CaseInsensitive)) {
    info("progress 0.03 Expanding CSO v1");
    QFile source(input);
    require(expanded.open(), "Cannot create temporary ISO");
    if (!source.open(QIODevice::ReadOnly) || !cso::expand(source, expanded)) {
      require(expanded.error() == QFileDevice::NoError,
              "Cannot write temporary ISO. Check available space.");
      info("wrong-input game Expected a readable PSP CISO v1 disc.");
      return 3;
    }
    expanded.close();
    input = expanded.fileName();
  }
  info("progress 0.05 Checking the US 1.02 disc");
  if (!valid(input)) {
    info("wrong-input game Choose the unmodified US 1.02 Astonishia Story ISO or CSO v1 "
         "(ULUS10083).");
    return 3;
  }
  if (managed && ready() && present("build-id") &&
      read("build-id") == version && present("game/disc/UMD_DATA.BIN") &&
      valid(retained)) {
    info("progress 1 Already built");
    return 0;
  }
  qputenv("PATH", (path("sdk/bin") + ";" + QDir::toNativeSeparators(root) +
                   ";" + qEnvironmentVariable("SystemRoot") + "/System32")
                      .toLocal8Bit());
  for (auto v : {"GCC_EXEC_PREFIX", "COMPILER_PATH", "LIBRARY_PATH",
                 "CPLUS_INCLUDE_PATH", "CPATH"})
    qunsetenv(v);
  qputenv("PSPRECOMP_TOOLCHAIN_ROOT", path("toolchain/psprism").toLocal8Bit());
  qputenv("PSPRECOMP_PSPDECRYPT", path("bin/pspdecrypt.exe").toLocal8Bit());
  info("progress 0.15 Extracting disc and translating PSP code");
  QTemporaryDir work(QDir::currentPath() + "/setup-XXXXXX");
  require(work.isValid(), "Cannot create setup directory");
  QProcess init;
  init.setProcessChannelMode(QProcess::MergedChannels);
  init.start(path("bin/psprism.exe"),
             {"init", input, "--display-name", "Astonishia Story",
              "--project-name", "astonishia", "--output", work.filePath("game"),
              "--extract-disc", "-y"});
  finish(init);
  const QDir generated(work.filePath("game"));
  require(present(generated.filePath("disc/PSP_GAME/USRDIR/asto.dat")) &&
              valid(generated.filePath("original/disc.iso")),
          "Incomplete extraction");
  for (auto marker : {"complete", "build-id"})
    require(!QFile::exists(marker) || QFile::remove(marker),
            "Cannot reset build status");
  // Replace generated inputs only. Leave saves, states and player settings in
  // place.
  QDir old("game/src/generated");
  require(!old.exists() || old.removeRecursively(),
          "Cannot refresh generated files");
  QDirIterator it(generated.path(), QDir::Files, QDirIterator::Subdirectories);
  while (it.hasNext()) {
    const auto src = it.next();
    const auto dst = "game/" + generated.relativeFilePath(src);
    require(QDir().mkpath(QFileInfo(dst).path()), "Cannot create " + dst);
    if (dst == retained && valid(retained))
      continue;
    save(dst, read(src));
  }
  if (managed)
    save("DejaVuSansCondensed.ttf", read(path("DejaVuSansCondensed.ttf")));
  require(QDir().mkpath("obj"), "Cannot create object folder");
  auto entry = read("game/platform/windows/main.cpp");
  const QByteArray hook = "const auto resources = executable.parent_path();";
  require(entry.contains(hook), "Unexpected Windows entry point");
  entry.replace(
      hook, R"(const auto resources = executable.parent_path() / ".support";)");
  save("obj/entry.cpp", entry);
  QStringList flags = {"-std=c++20",
                       "-O2",
                       "-DNDEBUG",
                       "-I" + path("toolchain/psprism"),
                       "-Igame",
                       "-Igame/include",
                       "-Igame/src/generated",
                       "-Igame/platform",
                       "-Igame/runtime/include",
                       "-Igame/runtime/include/pspsdk",
                       "-I" + path("templates/platform/linux"),
                       "-I" + path("templates/patches")};
  QString compiler = path("sdk/bin/g++.exe");
  QStringList link = {"-s", "-o", gamePath};
  flags << "-idirafter" << path("sdk/include") << "-DNOMINMAX"
        << "-Wa,-mbig-obj";
  link << "-B" + QDir::fromNativeSeparators(path("sdk/lib")) + "/"
       << "-L" + path("sdk/lib") << "-mwindows";
  QStringList files;
  for (auto f : QDir("game/src/generated")
                    .entryList({"native_unity_*.cpp"}, QDir::Files))
    files << "game/src/generated/" + f;
  require(!files.empty(), "No generated translation units");
  files << "game/src/generated/dispatch.cpp" << "obj/entry.cpp"
        << "game/platform/windows/platform.cpp"
        << path("templates/patches/cheats.cpp")
        << path("templates/patches/map_sprites.cpp");
  std::deque<std::unique_ptr<QProcess>> jobs;
  int i = 0;
  for (auto f : files) {
    auto obj = "obj/" + QFileInfo(f).baseName() + ".o";
    link << obj;
    info("progress " + QString::number(0.2 + 0.7 * i / files.size()) +
         " Compiling " + f);
    info(QString("Building CXX %1/%2 %3").arg(++i).arg(files.size()).arg(f));
    auto &p = jobs.emplace_back(std::make_unique<QProcess>());
    p->setProcessChannelMode(QProcess::MergedChannels);
    p->start(compiler, flags + QStringList{"-c", f, "-o", obj});
    if (jobs.size() >= size_t(qBound(1, QThread::idealThreadCount(), 5))) {
      finish(*jobs.front());
      jobs.pop_front();
    }
  }
  for (auto &p : jobs)
    finish(*p);
  info("progress 0.92 Linking CXX executable...");
  link << path("lib/runtime.a") << path("lib/libSDL2.dll.a")
       << path("lib/libSDL2_image.dll.a") << path("lib/libSDL2_ttf.dll.a")
       << "-lopengl32" << "-lxaudio2_9" << "-lole32" << "-lshell32"
       << "-luser32";
  for (auto n : {"avcodec", "avformat", "avutil", "swscale"})
    link << path("lib/" + QString(n) + ".lib");
  QProcess ld;
  ld.setProcessChannelMode(QProcess::MergedChannels);
  ld.start(compiler, link);
  finish(ld);
  for (QString f : {"guest_image.bin", "relocations.bin"})
    save(f, read("game/src/generated/" + f));
  save("build-id", version);
  save("complete", "ULUS10083\n");
  info("progress 1 Build complete.");
  return 0;
} catch (const std::exception &e) {
  info(e.what());
  return 1;
}
