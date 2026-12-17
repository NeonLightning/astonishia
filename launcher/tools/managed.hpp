// RecompLauncher runs both commands without a Qt GUI. Keep the process
// attached so cancellation, diagnostics and exit status reach the caller.
static int managedLaunch(QStringList args) {
  auto error = [](QString reason) {
    fprintf(stderr, "%s\n", reason.toUtf8().constData());
    return 2;
  };
  const QString data = QDir::fromNativeSeparators(qEnvironmentVariable("RECOMPLAUNCHER_DATA"));
  if (!QDir::isAbsolutePath(data) || data.isEmpty())
    return error("An absolute RECOMPLAUNCHER_DATA directory is required.");
  const QDir install(QCoreApplication::applicationDirPath());
  const QString bundle = install.filePath(".support");
  const QString work = QDir(data).filePath(".support");
  if (!QDir().mkpath(work + "/logs") || !QDir::setCurrent(work) ||
      !QDir().mkpath("tmp"))
    return error("Cannot write to the RecompLauncher data directory.");
  QLockFile lock("session.lock");
  lock.setStaleLockTime(0);
  if (!lock.tryLock()) return error("Close the running game or build first.");
  const bool setup = args.takeFirst() == "--prepare";
  QProcess child;
  child.setWorkingDirectory(work);
  auto env = QProcessEnvironment::systemEnvironment();
  for (auto key : {"TMP", "TEMP", "TMPDIR"})
    env.insert(key, QDir::toNativeSeparators(work + "/tmp"));
  env.insert("XDG_CACHE_HOME", work + "/cache");
#ifdef Q_OS_WIN
  env.insert("PATH", QDir::toNativeSeparators(install.path()) + ";" + env.value("PATH"));
#else
  const auto cmake = bundle + "/sdk/usr/bin/cmake";
#endif
  child.setProcessEnvironment(env);
  child.setProcessChannelMode(QProcess::MergedChannels);
  QFile log(setup ? "logs/prepare.log" : "logs/game.log");
  if (!log.open(QIODevice::WriteOnly | QIODevice::Truncate))
    return error("Cannot open the game log.");
  if (setup) {
    if (args.size() > 1 || (!args.isEmpty() && !args.first().startsWith("--game=")))
      return error("Expected --prepare --game=<ISO or CSO path>.");
#ifdef Q_OS_WIN
    child.start(install.filePath("Build.exe"), {"--managed-build", args.value(0).mid(7)});
#else
    child.start(cmake, {"-DIMAGE=" + QDir::fromNativeSeparators(args.value(0).mid(7)),
                        "-DMANAGED=ON", "-P", bundle + "/scripts/setup.cmake"});
#endif
  } else {
    if (!ready() || !present("build-id") || readText("build-id") != readText(bundle + "/payload-id"))
      return error("Run Easy Setup to build this version before playing.");
    child.start(QFileInfo(gamePath).absoluteFilePath(), args);
  }
  if (!child.waitForStarted()) return error(child.errorString());
  auto drain = [&] {
    auto bytes = child.readAll();
    log.write(bytes);
    log.flush();
    fwrite(bytes.constData(), 1, bytes.size(), stdout);
    fflush(stdout);
  };
  while (child.state() != QProcess::NotRunning) {
    child.waitForReadyRead(500);
    drain();
  }
  drain();
  return child.exitStatus() == QProcess::NormalExit ? child.exitCode() : 1;
}
