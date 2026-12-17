#pragma once
#include <QtWidgets>
#include <algorithm>
#include <functional>

// Check the v3 header and ULUS10083 image before offering Continue. The
// runtime verifies the complete payload checksum before restoring memory.
static bool compatibleState(const QString &path) {
  QFile file(path);
  if (QFileInfo(path).isSymLink() || !file.open(QIODevice::ReadOnly) ||
      file.size() < 0x1800030)
    return false;
  QDataStream in(&file);
  in.setByteOrder(QDataStream::LittleEndian);
  quint64 magic, version, size, checksum, image;
  quint32 base, ram;
  in >> magic >> version >> size >> checksum >> image >> base >> ram;
  return in.status() == QDataStream::Ok && magic == 0x315453474e4552ULL &&
         version == 3 && size == quint64(file.size() - 32) &&
         image == 0x5220353ca9ec6c2dULL && base == 0x08800000 &&
         ram == 0x01800000;
}
static QFileInfoList saves() {
  QDir dir(QDir("game").absolutePath() + "/states");
  auto files = dir.entryInfoList({"*.rgs"}, QDir::Files | QDir::NoSymLinks);
  QDir history(dir.filePath("quicksaves"));
  files += history.entryInfoList({"previous.rgs", "older.rgs"},
                                 QDir::Files | QDir::NoSymLinks);
  std::stable_sort(files.begin(), files.end(),
                   [](const auto &a, const auto &b) {
                     return a.lastModified() > b.lastModified();
                   });
  return files;
}

static QString saveTitle(const QFileInfo &file) {
  if (file.dir().dirName() == "quicksaves")
    return file.fileName() == "previous.rgs" ? "Previous quicksave"
                                             : "Older quicksave";
  return file.fileName() == "slot1.rgs" ? "Quicksave" : file.completeBaseName();
}

static QString latestState() {
  for (const auto &file : saves())
    if (compatibleState(file.absoluteFilePath()))
      return file.absoluteFilePath();
  return {};
}

static void browseStates(QWidget *parent,
                         const std::function<void(QString)> &launchGame) {
  QDialog dialog(parent);
  dialog.setWindowTitle("Save States");
  dialog.resize(610, 535);
  auto *layout = new QVBoxLayout(&dialog);
  layout->setContentsMargins(20, 20, 20, 20);
  layout->setSpacing(12);
  auto *help = new QLabel(
      "↑ ↓ Choose save    Enter / A Load    ← → Actions    Esc / B Back");
  layout->addWidget(help);
  auto *list = new QListWidget;
  list->setIconSize(QSize(160, 91));
  list->setStyleSheet(
      "QListWidget {background:#291b33;border:1px solid #b599bf;} "
      "QListWidget::item "
      "{padding:8px;border-bottom:1px solid #503959;} "
      "QListWidget::item:selected {background:#765471;} QListWidget::item:selected:focus {background:#ffe000;color:#251938;}");
  layout->addWidget(list);
  auto *actions = new QHBoxLayout;
  auto *fresh = new QPushButton("New Game");
  auto *name = new QPushButton;
  auto *remove = new QPushButton("Delete…");
  auto *load = new QPushButton("Load State");
  load->setObjectName("action");
  load->setProperty("primary", true);
  for (auto *button : {fresh, name, remove, load})
    actions->addWidget(button);
  layout->addLayout(actions);
  const auto selected = [list] {
    return list->currentItem()
               ? list->currentItem()->data(Qt::UserRole).toString()
               : QString();
  };
  const auto rotating = [&] {
    QFileInfo file(selected());
    return file.fileName().compare("slot1.rgs", Qt::CaseInsensitive) == 0 ||
           file.dir().dirName() == "quicksaves";
  };
  const auto updateActions = [&] {
    name->setText(rotating() ? "Save a Copy…" : "Rename…");
    name->setEnabled(!selected().isEmpty());
    remove->setEnabled(!selected().isEmpty());
    load->setEnabled(compatibleState(selected()));
  };
  QObject::connect(list, &QListWidget::currentRowChanged, &dialog,
                   updateActions);
  const auto populate = [&](const QString &preferred) {
    list->clear();
    int row = 0;
    for (const auto &file : saves()) {
      const auto path = file.absoluteFilePath();
      const auto stamp =
          file.lastModified().toString("ddd, MMM d yyyy  ·  hh:mm:ss");
      QPixmap preview(path + ".bmp");
      if (preview.isNull()) {
        preview = QPixmap(160, 91);
        preview.fill(QColor("#242a29"));
        QPainter painter(&preview);
        painter.setPen(QColor("#aaaead"));
        painter.drawText(preview.rect(), Qt::AlignCenter, "No preview");
      }
      auto *item = new QListWidgetItem(QIcon(preview),
                                       saveTitle(file) + "\n" + stamp, list);
      item->setData(Qt::UserRole, path);
      item->setToolTip(file.fileName());
      if (!compatibleState(path))
        item->setText(item->text() + "  ·  Incompatible");
      item->setData(Qt::UserRole + 1, file.lastModified());
      if (path == preferred)
        row = list->count() - 1;
    }
    if (!list->count()) {
      auto *empty = new QListWidgetItem(
          "Press F5 during gameplay to create your first save state.", list);
      empty->setFlags(Qt::NoItemFlags);
    } else
      list->setCurrentRow(row);
    updateActions();
  };
  populate(latestState());
  QObject::connect(remove, &QPushButton::clicked, &dialog, [&] {
    const auto path = selected();
    if (path.isEmpty())
      return;
    const auto stamp = list->currentItem()->data(Qt::UserRole + 1).toDateTime();
    QMessageBox confirm(QMessageBox::Warning, "Delete save state",
                        QString("Permanently delete “%1” and its preview?")
                            .arg(saveTitle(QFileInfo(path))),
                        QMessageBox::Yes | QMessageBox::Cancel, &dialog);
    confirm.setTextFormat(Qt::PlainText);
    confirm.setDefaultButton(QMessageBox::Cancel);
    if (confirm.exec() != QMessageBox::Yes)
      return;
    if (QFileInfo(path).lastModified() != stamp) {
      QMessageBox::warning(
          &dialog, "Save States",
          "The selected save changed. Check the refreshed list.");
    } else if (!QFile::remove(path)) {
      QMessageBox::warning(&dialog, "Save States",
                           "Could not delete this save state.");
    } else if (QFile::exists(path + ".bmp") && !QFile::remove(path + ".bmp")) {
      QMessageBox::warning(
          &dialog, "Save States",
          "The save was deleted, but its preview could not be removed.");
    }

    populate(latestState());
  });
  QObject::connect(name, &QPushButton::clicked, &dialog, [&] {
    const auto path = selected();
    const bool copy = rotating();
    bool ok = false;
    const auto title =
        QInputDialog::getText(
            &dialog, copy ? "Save a Copy" : "Rename Save State", "Save name",
            QLineEdit::Normal, saveTitle(QFileInfo(path)), &ok)
            .trimmed();
    if (!ok)
      return;
    static const QRegularExpression invalid(
        R"re([<>:"/\\|?*\x00-\x1f]|[.]$|^(slot1|con|prn|aux|nul|com[1-9]|lpt[1-9])(\.|$))re",
        QRegularExpression::CaseInsensitiveOption);
    if (title.startsWith('.') || title.isEmpty() || title.size() > 80 ||
        title.contains(invalid)) {
      QMessageBox::warning(&dialog, "Invalid name",
                           "Choose a valid filename of up to 80 characters. "
                           "The name slot1 is reserved.");
      return;
    }
    const auto dest = QDir("game").absolutePath() + "/states/" + title + ".rgs";
    if (dest == path)
      return;
    const auto preview = path + ".bmp";
    const bool hasImage = QFile::exists(preview);
    if (QFile::exists(dest) || QFile::exists(dest + ".bmp") ||
        (hasImage && !QFile::copy(preview, dest + ".bmp"))) {
      QMessageBox::warning(&dialog, "Save States",
                           "Choose another name or check folder permissions.");
      return;
    }
    if (!(copy ? QFile::copy(path, dest) : QFile::rename(path, dest))) {
      if (hasImage)
        QFile::remove(dest + ".bmp");
      QMessageBox::warning(
          &dialog, "Save States",
          "Could not save the file. Check the name and folder permissions.");
      return;
    }
    if (!copy && hasImage)
      QFile::remove(preview);

    populate(dest);
  });
  QObject::connect(fresh, &QPushButton::clicked, &dialog,
                   [&] { dialog.done(2); });
  QObject::connect(load, &QPushButton::clicked, &dialog, &QDialog::accept);
  QObject::connect(list, &QListWidget::itemDoubleClicked, load,
                   &QPushButton::click);
  const int result = dialog.exec();
  if (result == QDialog::Rejected)
    return;

  launchGame(result == 2 ? QString() : selected());
}
