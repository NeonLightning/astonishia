#pragma once
#include <QtWidgets>
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <memory>
#include <vector>

class LauncherNavigation final : public QObject {
  struct Pad {
    std::unique_ptr<SDL_GameController, decltype(&SDL_GameControllerClose)>
        handle;
    int held = -1;
    qint64 repeatAt = 0;
    explicit Pad(SDL_GameController *controller)
        : handle(controller, SDL_GameControllerClose) {}

    int read() const {
      auto down = [&](SDL_GameControllerButton b) {
        return SDL_GameControllerGetButton(handle.get(), b);
      };
      if (down(SDL_CONTROLLER_BUTTON_B))
        return Qt::Key_Escape;
      if (down(SDL_CONTROLLER_BUTTON_A))
        return Qt::Key_Return;
      if (down(SDL_CONTROLLER_BUTTON_LEFTSHOULDER))
        return Qt::Key_PageUp;
      if (down(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))
        return Qt::Key_PageDown;
      if (down(SDL_CONTROLLER_BUTTON_DPAD_UP))
        return Qt::Key_Up;
      if (down(SDL_CONTROLLER_BUTTON_DPAD_DOWN))
        return Qt::Key_Down;
      if (down(SDL_CONTROLLER_BUTTON_DPAD_LEFT))
        return Qt::Key_Left;
      if (down(SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
        return Qt::Key_Right;
      int x =
          SDL_GameControllerGetAxis(handle.get(), SDL_CONTROLLER_AXIS_LEFTX);
      int y =
          SDL_GameControllerGetAxis(handle.get(), SDL_CONTROLLER_AXIS_LEFTY);
      if (std::max(std::abs(x), std::abs(y)) < 16000)
        return 0;
      if (std::abs(x) > std::abs(y))
        return x < 0 ? Qt::Key_Left : Qt::Key_Right;
      return y < 0 ? Qt::Key_Up : Qt::Key_Down;
    }
  };

  std::vector<Pad> pads;
  QTimer timer;
  QElapsedTimer clock;
  QPointer<QWidget> previousWindow;

  void connectPad(int index) {
    if (!SDL_IsGameController(index))
      return;
    const auto id = SDL_JoystickGetDeviceInstanceID(index);
    for (const auto &pad : pads)
      if (SDL_JoystickInstanceID(
              SDL_GameControllerGetJoystick(pad.handle.get())) == id)
        return;
    if (auto *controller = SDL_GameControllerOpen(index))
      pads.emplace_back(controller);
  }

  void poll() {
    SDL_Event event;
    while (SDL_PollEvent(&event))
      if (event.type == SDL_CONTROLLERDEVICEADDED)
        connectPad(event.cdevice.which);
    std::erase_if(pads, [](const Pad &p) {
      return !SDL_GameControllerGetAttached(p.handle.get());
    });
    QWidget *window = QApplication::activePopupWidget();
    if (!window)
      window = QApplication::activeWindow();
    const bool changed = previousWindow != window;
    previousWindow = window;
    const auto now = clock.elapsed();
    for (auto &pad : pads) {
      int key = pad.read();
      if (changed || !window ||
          QGuiApplication::applicationState() != Qt::ApplicationActive)
        pad.held = -1;
      // Require neutral after focus changes, reconnects and dialog transitions.
      if (!key) {
        pad.held = 0;
        continue;
      }
      if (pad.held < 0)
        continue;
      const bool arrow = key >= Qt::Key_Left && key <= Qt::Key_Down;
      if (pad.held == key && (!arrow || now < pad.repeatAt))
        continue;
      pad.repeatAt = now + (pad.held == key ? 110 : 380);
      pad.held = key;
      QWidget *target = window->focusWidget();
      if (!target)
        target = window;
      // A button can enter a nested dialog event loop. Finish polling first.
      for (auto type : {QEvent::KeyPress, QEvent::KeyRelease})
        QCoreApplication::postEvent(target,
                                    new QKeyEvent(type, key, Qt::NoModifier));
    }
  }

  static void traverse(QWidget *w, bool forward) {
    QWidget *next = w;
    do {
      next = forward ? next->nextInFocusChain() : next->previousInFocusChain();
      if (next->isVisible() && next->isEnabled() &&
          (next->focusPolicy() & Qt::TabFocus) && !next->focusProxy()) {
        next->setFocus(Qt::TabFocusReason);
        return;
      }
    } while (next != w);
  }

  bool eventFilter(QObject *object, QEvent *event) override {
    if (event->type() != QEvent::KeyPress || QApplication::activePopupWidget())
      return false;
    auto *w = qobject_cast<QWidget *>(object);
    auto *e = static_cast<QKeyEvent *>(event);
    if (!w || w != QApplication::focusWidget() ||
        e->modifiers() != Qt::NoModifier)
      return false;
    auto *window = w->window();
    if (qobject_cast<QFileDialog *>(window) ||
        qobject_cast<QInputDialog *>(window))
      return false;
    const int k = e->key();
    const bool enter = k == Qt::Key_Enter || k == Qt::Key_Return;
    const bool vertical = k == Qt::Key_Up || k == Qt::Key_Down;
    const bool horizontal = k == Qt::Key_Left || k == Qt::Key_Right;
    if (e->isAutoRepeat() && (enter || k == Qt::Key_Escape))
      return true;
    if (enter && qobject_cast<QSlider *>(w)) {
      traverse(w, true);
      return true;
    }
    if (k == Qt::Key_Escape && !qobject_cast<QDialog *>(window)) {
      if (!e->isAutoRepeat())
        window->close();
      return true;
    }
    if (auto *tabs = window->findChild<QTabWidget *>()) {
      if (k == Qt::Key_PageUp || k == Qt::Key_PageDown) {
        const int step = k == Qt::Key_PageDown ? 1 : -1;
        tabs->setCurrentIndex((tabs->currentIndex() + tabs->count() + step) %
                              tabs->count());
        traverse(tabs->tabBar(), true);
        return true;
      }
    }
    if (auto *list = window->findChild<QListWidget *>()) {
      if (w == list) {
        if (enter) {
          if (!e->isAutoRepeat())
            if (auto *load = window->findChild<QPushButton *>("action"))
              load->click();
          return true;
        }
        if (vertical && list->currentRow() >= 0 &&
            (k == Qt::Key_Up ? list->currentRow() > 0
                             : list->currentRow() + 1 < list->count()))
          return false;
      } else if (vertical) {
        list->setFocus(Qt::TabFocusReason);
        return true;
      }
    }
    if (auto *button = qobject_cast<QAbstractButton *>(w)) {
      if (enter) {
        if (!e->isAutoRepeat())
          button->click();
        return true;
      }
    }
    if (auto *combo = qobject_cast<QComboBox *>(w)) {
      if (enter) {
        if (!e->isAutoRepeat())
          combo->showPopup();
        return true;
      }
      if (horizontal) {
        combo->setCurrentIndex(
            qBound(0, combo->currentIndex() + (k == Qt::Key_Right ? 1 : -1),
                   combo->count() - 1));
        return true;
      }
    }
    if (qobject_cast<QPlainTextEdit *>(w) && vertical)
      return false;
    if (horizontal &&
        (qobject_cast<QSlider *>(w) || qobject_cast<QTabBar *>(w)))
      return false;
    if (vertical || horizontal) {
      traverse(w, k == Qt::Key_Down || k == Qt::Key_Right);
      return true;
    }
    return false;
  }

public:
  LauncherNavigation() {
    qApp->installEventFilter(this);
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
      return;
    for (int i = 0; i < SDL_NumJoysticks(); ++i)
      connectPad(i);
    clock.start();
    connect(&timer, &QTimer::timeout, this, &LauncherNavigation::poll);
    timer.start(16);
  }
  ~LauncherNavigation() override {
    if (timer.isActive()) {
      timer.stop();
      pads.clear();
      SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    }
  }
};
