#pragma once
#include "../../game/platform/linux/cheats.hpp"
#include "../stubs/ge/map_bounds.hpp"
#include <QtWidgets>

static QStringList gameArguments(const QSettings &prefs, const QString &state) {
  QStringList args;
  if (prefs.value("fullscreen", false).toBool())
    args << "--fullscreen";
  if (prefs.value("mute", false).toBool())
    args << "--mute";
  for (const auto &choice : astonishia::cheats)
    if (prefs.value(QString("cheats/") + choice.key, false).toBool())
      args << "--cheat" << choice.key;
  if (!state.isEmpty())
    args << "--load-state" << state;
  return args;
}

static void settings(QWidget *parent, QSettings &prefs) {
  QDialog dlg(parent);
  dlg.setWindowTitle("Settings");
  dlg.setMinimumSize(580, 420);
  QVBoxLayout box(&dlg);
  QTabWidget tabs;
  tabs.setStyleSheet(R"(
    QTabWidget::pane {border:1px solid #977999;background:#302039}
    QStackedWidget, QWidget[page="true"] {background:#302039}
    QCheckBox {spacing:10px}
    QCheckBox::indicator {width:15px;height:15px;border:2px solid #c3aabc;background:#26182d}
    QCheckBox::indicator:checked {background:#ffe000;border:2px solid #ffe99c}
    QCheckBox:focus {color:#ffe000}
    QSlider::groove:horizontal {height:5px;background:#725976}
    QSlider::handle:horizontal:focus {background:#fff4cf;border:2px solid #ffe000}
    QSlider::sub-page:horizontal {background:#e1b858}
    QSlider::handle:horizontal {background:#ffe000;width:14px;margin:-5px 0;border-radius:4px}
  )");
  box.addWidget(&tabs);
  tabs.tabBar()->setFocusPolicy(Qt::ClickFocus);
  QWidget graphics, game, cheats;
  for (auto *page : {&graphics, &game, &cheats}) {
    page->setProperty("page", true);
    page->setAttribute(Qt::WA_StyledBackground);
  }
  tabs.addTab(&graphics, "Graphics");
  tabs.addTab(&game, "Game Options");
  QFormLayout form(&graphics);
  form.setContentsMargins(20, 20, 20, 20);
  form.setSpacing(14);
  const QStringList modes{"fit", "integer", "stretch"};
  QComboBox display, filter;
  display.addItems({"Fit to window", "Integer scale", "Stretch to fill"});
  filter.addItems({"Original", "Bilinear", "Sharp bilinear + scanlines",
                   "Advanced AA", "LCD3x", "Sharp bilinear", "Scale2x"});
  display.setCurrentIndex(
      qMax(0, int(modes.indexOf(readText("game/display-scale.txt")))));
  int index = readText("game/filter.txt").toInt();
  filter.setCurrentIndex(index >= 0 && index < filter.count() ? index : 0);
  form.addRow("Display &scaling", &display);
  form.addRow("&Filter", &filter);
  QSlider smooth(Qt::Horizontal);
  smooth.setRange(0, 10);
  smooth.setPageStep(1);
  smooth.setValue(readText("game/smoothing-percent.txt").toInt() / 10);
  QLabel amount;
  amount.setMinimumWidth(amount.fontMetrics().horizontalAdvance("100%") + 6);
  auto update = [&] {
    amount.setText(QString::number(smooth.value() * 10) + "%");
  };
  QObject::connect(&smooth, &QSlider::valueChanged, &dlg, update);
  update();
  auto row = new QHBoxLayout;
  row->addWidget(&smooth);
  row->addWidget(&amount);
  form.addRow("Smoothing", row);
  QComboBox mapZoom;
  mapZoom.setObjectName("mapZoom");
  mapZoom.addItem("Off", 0);
  for (int percent = FieldBounds::step; percent <= FieldBounds::maximum;
       percent += FieldBounds::step)
    mapZoom.addItem(QString::number(percent) + "%", percent);
  mapZoom.setCurrentIndex(mapZoom.findData(
      FieldBounds::validated(readText("game/map-zoom.txt").toInt())));
  mapZoom.setToolTip("Show more terrain on field maps. Smaller areas limit zoom.");
  form.addRow("Map zoom &out", &mapZoom);
  QCheckBox fullscreen("Start fullscreen");
  fullscreen.setChecked(prefs.value("fullscreen", false).toBool());
  form.addRow(&fullscreen);
  form.addRow(
      new QLabel("Esc opens the menu. Alt+Enter toggles fullscreen.\n"
                 "F11 changes display scaling. F12 changes filters."));
  QVBoxLayout play(&game);
  play.setContentsMargins(20, 20, 20, 20);
  play.setSpacing(14);
  QCheckBox mute("Mute audio"),
      resume("Automatically load the latest save state");
  mute.setChecked(prefs.value("mute", false).toBool());
  resume.setChecked(prefs.value("autoload", true).toBool());
  for (auto *c : {&mute, &resume})
    play.addWidget(c);
  play.addWidget(
      new QLabel("F5 creates a quicksave. F8 restores it.\nChoose Save States "
                 "→ New Game to skip loading."));
  play.addStretch();
  tabs.addTab(&cheats, "Cheats");
  QVBoxLayout toggles(&cheats);
  toggles.setContentsMargins(20, 20, 20, 20);
  toggles.setSpacing(10);
  QMap<QString, QCheckBox *> choices;
  for (const auto &choice : astonishia::cheats) {
    auto *toggle = new QCheckBox(QString::fromUtf8(choice.label));
    auto key = QString("cheats/") + choice.key;
    toggle->setChecked(prefs.value(key, false).toBool());
    choices.insert(key, toggle);
    toggles.addWidget(toggle);
  }
  toggles.addStretch();
  toggles.addWidget(new QLabel("Make a separate save first. Cheats can affect "
                               "saved games\neven after you turn cheats off."));
  QDialogButtonBox buttons(QDialogButtonBox::Apply | QDialogButtonBox::Cancel);
  box.addWidget(new QLabel("PgUp / PgDn or LB / RB   Tabs      ↑ ↓   Move      ← →   Adjust"));
  box.addWidget(&buttons);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dlg,
                   &QDialog::reject);
  QObject::connect(
      buttons.button(QDialogButtonBox::Apply), &QPushButton::clicked, &dlg,
      [&] {
        const QMap<QString, QString> values{
            {"game/display-scale.txt", modes.at(display.currentIndex())},
            {"game/map-zoom.txt", mapZoom.currentData().toString()},
            {"game/filter.txt", QString::number(filter.currentIndex())},
            {"game/smoothing-percent.txt",
             QString::number(smooth.value() * 10)}};
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
          QSaveFile file(it.key());
          auto data = it.value().toUtf8();
          if (!file.open(QIODevice::WriteOnly) ||
              file.write(data) != data.size() || !file.commit()) {
            QMessageBox::warning(&dlg, "Settings",
                                 "Could not save " + it.key());
            return;
          }
        }
        prefs.setValue("fullscreen", fullscreen.isChecked());
        prefs.setValue("mute", mute.isChecked());
        prefs.setValue("autoload", resume.isChecked());
        for (auto it = choices.cbegin(); it != choices.cend(); ++it)
          prefs.setValue(it.key(), it.value()->isChecked());
        prefs.sync();
        if (prefs.status() != QSettings::NoError) {
          QMessageBox::warning(&dlg, "Settings",
                               "Could not write launcher.ini.");
          return;
        }
        dlg.accept();
      });
  display.setFocus();
  dlg.exec();
}
