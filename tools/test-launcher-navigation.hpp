// Run against the actual launcher in the isolated options test installation.
static void navigationTest() {
  QTimer::singleShot(600, [] {
    assert(QDir::current().dirName() == ".support");
    const int index = SDL_JoystickAttachVirtual(
        SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX,
        SDL_CONTROLLER_BUTTON_MAX, 0);
    auto *pad = SDL_JoystickOpen(index);
    if (!pad || !SDL_IsGameController(index))
      qFatal("No virtual gamepad");
    auto *timer = new QTimer(qApp);
    QObject::connect(timer, &QTimer::timeout, [=] {
      static int step = 0;
      static QPointer<QWidget> inactive;
      if (step == 21) {
        SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN, 1);
        QTimer::singleShot(140, [=] {
          SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN, 0);
        });
        ++step;
        return;
      }
      if (step == 22) {
        assert(!QApplication::activeWindow());
        assert(inactive && inactive->window()->focusWidget() == inactive);
        timer->stop();
        SDL_JoystickClose(pad);
        SDL_JoystickDetachVirtual(index);
        qApp->quit();
        return;
      }
      // Qt offscreen has no window manager to reactivate the parent.
      if (!QApplication::activeWindow() && !QApplication::activeModalWidget()) {
        for (auto *top : QApplication::topLevelWidgets())
          if (top->isVisible() && !top->parentWidget())
            top->activateWindow();
        return;
      }
      auto *w = QApplication::focusWidget();
      auto *button = qobject_cast<QAbstractButton *>(w);
      auto *combo = qobject_cast<QComboBox *>(w);
      fprintf(stderr, "step %d active=%d focus=%s %s popup=%d\n", step,
              int(qApp->applicationState()),
              w ? w->metaObject()->className() : "none",
              button ? qPrintable(button->text()) : "",
              !!QApplication::activePopupWidget());
      assert(w);
      auto press = [=](int key) {
        SDL_JoystickSetVirtualButton(pad, key, 1);
        QTimer::singleShot(140,
                           [=] { SDL_JoystickSetVirtualButton(pad, key, 0); });
      };
      auto keyboard = [=](int key) {
        QCoreApplication::postEvent(
            w, new QKeyEvent(QEvent::KeyPress, key, Qt::NoModifier));
      };
      switch (step++) {
      case 0:
        keyboard(Qt::Key_Down);
        break;
      case 1:
        assert(button && button->text() == "Save States");
        SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_LEFTY, 25000);
        QTimer::singleShot(140, [=] {
          SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_LEFTY, 0);
        });
        break;
      case 2:
        assert(button && button->text() == "Settings");
        press(SDL_CONTROLLER_BUTTON_A);
        break;
      case 3:
        assert(combo);
        press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        break;
      case 4:
        assert(combo && combo->currentIndex() == 1);
        press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        break;
      case 5:
        assert(combo && combo->count() == 7);
        press(SDL_CONTROLLER_BUTTON_A);
        break;
      case 6:
        assert(QApplication::activePopupWidget());
        press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        break;
      case 7:
        press(SDL_CONTROLLER_BUTTON_A);
        break;
      case 8:
        assert(combo && combo->currentIndex() == 1);
        press(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        break;
      case 9:
        assert(qobject_cast<QCheckBox *>(w));
        press(SDL_CONTROLLER_BUTTON_A);
        break;
      case 10:
        assert(button && button->isChecked());
        keyboard(Qt::Key_PageDown);
        break;
      case 11:
        assert(w->window()->findChild<QTabWidget *>()->currentIndex() == 2);
        press(SDL_CONTROLLER_BUTTON_B);
        break;
      case 12:
        assert(button && button->text() == "Settings");
        press(SDL_CONTROLLER_BUTTON_DPAD_UP);
        break;
      case 13:
        assert(button && button->text() == "Save States");
        press(SDL_CONTROLLER_BUTTON_A);
        break;
      case 14:
        assert(qobject_cast<QListWidget *>(w));
        press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        break;
      case 15:
        assert(button && button->text() == "New Game");
        press(SDL_CONTROLLER_BUTTON_B);
        break;
      case 16:
        assert(button && button->text() == "Save States");
        press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        break;
      case 17:
        press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        break;
      case 18:
        assert(button && button->text() == "Game setup");
        press(SDL_CONTROLLER_BUTTON_A);
        break;
      case 19:
        assert(w->window()->windowTitle() == "Game setup");
        press(SDL_CONTROLLER_BUTTON_B);
        break;
      case 20:
        assert(button && button->text() == "Game setup");
        inactive = w;
        qApp->setQuitOnLastWindowClosed(false);
        w->window()->hide();
        break;
      }
    });
    timer->start(380);
  });
}
