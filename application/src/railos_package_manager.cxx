#include <iostream>
#include <qmessagebox.h>
#include <railos_package_manager.hxx>

namespace RailOSPkgManager {
PkgManager::PkgManager() {
  qDebug() << "Starting manager...";
  qDebug() << "Setting main window size...";
  setWindowTitle(APPLICATION_TITLE);
  setFixedSize(WINDOW_WIDTH, WINDOW_HEIGHT);
  info_label_->setGeometry(TABLE_OFFSET_X, TABLE_OFFSET_Y - 40, TABLE_WIDTH,
                           50);

  qDebug() << "Setting selection behaviour...";
  installed_pkg_view_->setSelectionBehavior(QAbstractItemView::SelectRows);

  qDebug() << "Setting installed packages panel size...";
  installed_pkg_view_->setGeometry(TABLE_OFFSET_X, TABLE_OFFSET_Y, TABLE_WIDTH,
                                   TABLE_HEIGHT);

  for (unsigned int i{0}; i < installed_pkg_view_->columnCount(); ++i) {
    installed_pkg_view_->setColumnWidth(i, COLUMN_WIDTHS[i]);
  }
  installed_pkg_view_->setFont(FONT_TYPE);
  installed_pkg_view_->setGridStyle(Qt::NoPen);
  installed_pkg_view_->setAlternatingRowColors(true);
  installed_pkg_view_->setHorizontalHeaderLabels(COLUMN_HEADERS);

  qDebug() << "Setting up buttons...";
  // Arrange buttons
  qDebug() << "Setting Install Button...";
  buttons_["install"]->setGeometry(TABLE_OFFSET_X,
                                   TABLE_OFFSET_Y + TABLE_HEIGHT + 20,
                                   BUTTON_WIDTH * 0.8, BUTTON_HEIGHT);

  qDebug() << "Setting Create Button...";
  buttons_["create"]->setGeometry(
      TABLE_OFFSET_X + (BUTTON_WIDTH * 0.9 / 3 + TABLE_WIDTH / TABLE_NCOLS),
      TABLE_OFFSET_Y + TABLE_HEIGHT + 20, BUTTON_WIDTH * 0.8, BUTTON_HEIGHT);
  qDebug() << "Setting Uninstall Button...";
  buttons_["uninstall"]->setGeometry(
      TABLE_OFFSET_X + 2 * (BUTTON_WIDTH * 0.9 / 3 + TABLE_WIDTH / TABLE_NCOLS),

      TABLE_OFFSET_Y + TABLE_HEIGHT + 20, BUTTON_WIDTH * 0.8, BUTTON_HEIGHT);
  qDebug() << "Setting GitHub Button...";
  buttons_["github"]->setGeometry(TABLE_OFFSET_X + 100,
                                  TABLE_OFFSET_Y + TABLE_HEIGHT + 65,
                                  0.7 * BUTTON_WIDTH, BUTTON_HEIGHT);
  qDebug() << "Setting Path Button...";
  buttons_["railospath"]->setGeometry(TABLE_OFFSET_X + 230,
                                      TABLE_OFFSET_Y + TABLE_HEIGHT + 65,
                                      0.7 * BUTTON_WIDTH, BUTTON_HEIGHT);
  qDebug() << "Setting RailOS Directory Button...";
  buttons_["open_railos_dir"]->setGeometry(TABLE_OFFSET_X + 360,
                                           TABLE_OFFSET_Y + TABLE_HEIGHT + 65,
                                           0.8 * BUTTON_WIDTH, BUTTON_HEIGHT);
  qDebug() << "Setting Edit Button...";
  buttons_["edit"]->setGeometry(TABLE_OFFSET_X + 100,
                                buttons_.at("open_railos_dir")->y() +
                                    buttons_.at("open_railos_dir")->height() +
                                    5,
                                0.7 * BUTTON_WIDTH, BUTTON_HEIGHT);
  qDebug() << "Setting RailOS Launch Button...";
  buttons_["launch_railos"]->setGeometry(
      WINDOW_WIDTH - (0.8 * BUTTON_WIDTH + TABLE_OFFSET_X), TABLE_OFFSET_Y - 35,
      0.8 * BUTTON_WIDTH, BUTTON_HEIGHT);
  buttons_["launch_railos"]->raise();

  qDebug() << "Creating advanced features...";
  // Enable Advanced Features
  advanced_select_->move(TABLE_OFFSET_X, TABLE_OFFSET_Y + TABLE_HEIGHT + 70);
  advanced_select_->setChecked(false);
  buttons_["github"]->hide();
  buttons_["edit"]->hide();
  buttons_["railospath"]->hide();
  buttons_["open_railos_dir"]->hide();
  buttons_["github"]->setEnabled(false);
  buttons_["railospath"]->setEnabled(false);
  buttons_["open_railos_dir"]->setEnabled(false);

  qDebug() << "Linking buttons...";
  connect(advanced_select_, &QCheckBox::clicked, this,
          &PkgManager::on_AdvancedCheckBoxClicked);
  connect(buttons_["install"], &QPushButton::clicked, this,
          &PkgManager::on_InstallButtonClicked);
  connect(buttons_["uninstall"], &QPushButton::clicked, this,
          &PkgManager::on_UninstallButtonClicked);
  connect(buttons_["create"], &QPushButton::clicked, this,
          &PkgManager::on_CreateButtonClicked);
  connect(buttons_["edit"], &QPushButton::clicked, this,
          &PkgManager::on_EditProjectClicked);
  connect(buttons_["github"], &QPushButton::clicked, this,
          &PkgManager::on_GitHubClicked);
  connect(buttons_["railospath"], &QPushButton::clicked, this,
          &PkgManager::on_RailOSPathClicked);
  connect(buttons_["open_railos_dir"], &QPushButton::clicked, this,
          &PkgManager::on_RailOSDirOpenClicked);
  connect(buttons_["launch_railos"], &QPushButton::clicked, this,
          &PkgManager::on_RailOSLaunchClicked);

  const auto get_github_repos_{railos_package_manager::get_repositories()};

  if (get_github_repos_.has_value()) {
    github_repositories_ = get_github_repos_.value();
  }

  loadCache();
  buildURLForm_();
  buildPackageForm_();
  populateTable_();
}
void RailOSPkgManager::PkgManager::buildURLForm_() {
  const int window_x_ = this->geometry().x() + this->width() / 4;
  const int window_y_ = this->geometry().y() + this->height() / 4;

  url_form_->setGeometry(window_x_, window_y_, 450, 250);
  url_form_->setWindowTitle("Fetch GitHub Project");

  branch_entry_ = new QLineEdit(url_form_);

  buttons_["confirm_fetch"] = new QPushButton(QPushButton::tr("Ok"), url_form_);
  buttons_["cancel_fetch"] =
      new QPushButton(QPushButton::tr("Cancel"), url_form_);

  buttons_["confirm_fetch"]->move(200, 200);
  buttons_["cancel_fetch"]->move(300, 200);

  connect(buttons_["cancel_fetch"], &QPushButton::clicked, this,
          &PkgManager::on_GitHubCancelClicked);
  connect(buttons_["confirm_fetch"], &QPushButton::clicked, this,
          &PkgManager::on_GitHubOkClicked);

  url_entry_ = new QComboBox(url_form_);
  connect(url_entry_, &QComboBox::currentTextChanged, this,
          &PkgManager::on_GitHubDropdownSelect);

  url_entry_->setEditable(true);

  if (github_repositories_.empty()) {
    url_entry_->setEditText("Railway-Op-Sim/");
  }

  QString default_;

  for (const auto [repo, _] : github_repositories_) {
    if (default_.isEmpty())
      default_ = QString::fromStdString(repo);
    url_entry_->addItem(QString("Railway-Op-Sim/") +
                        QString::fromStdString(repo));
  }

  url_label_->move(20, 20);
  url_entry_->setGeometry(20, 50, 350, url_entry_->height());

  branch_label_->move(20, 100);
  if (github_repositories_.contains(url_entry_->currentText().toStdString())) {
    branch_entry_->setText(default_);
  }
  branch_entry_->setGeometry(20, 130, 200, branch_entry_->height());

  url_form_->hide();
}
QList<QList<QTableWidgetItem *>> PkgManager::getTableInfo_() {
  QList<QList<QTableWidgetItem *>> info_;
  const auto get_pkgs_{railos_package_manager::get_installed(
      config_.railos_location.value(), false)};

  if (!get_pkgs_.has_value()) {
    QMessageBox::critical(
        this, QMessageBox::tr("Failed to Get Installed Content"),
        QMessageBox::tr((std::string("Could not retrieve project listing. ") +
                         get_pkgs_.error().error_msg.value_or(""))
                            .c_str()));
    return QList<QList<QTableWidgetItem *>>{};
  }

  installed_ = get_pkgs_.value();

  for (auto &table : get_pkgs_.value()) {
    std::stringstream ss;
    ss << table.second.version();
    QList<QTableWidgetItem *> row_;
    row_.push_back(
        new QTableWidgetItem(QString::fromStdString(table.second.name())));
    row_[row_.size() - 1]->setFlags(row_[row_.size() - 1]->flags() &
                                    ~Qt::ItemIsEditable);
    row_.push_back(new QTableWidgetItem(QString::fromStdString(ss.str())));
    row_[row_.size() - 1]->setFlags(row_[row_.size() - 1]->flags() &
                                    ~Qt::ItemIsEditable);
    row_.push_back(
        new QTableWidgetItem(QString::fromStdString(table.second.author())));
    row_[row_.size() - 1]->setFlags(row_[row_.size() - 1]->flags() &
                                    ~Qt::ItemIsEditable);
    row_.push_back(new QTableWidgetItem(QString::fromStdString(table.first)));
    row_[row_.size() - 1]->setFlags(row_[row_.size() - 1]->flags() &
                                    ~Qt::ItemIsEditable);
    info_.push_back(row_);
  }
  return info_;
}

void PkgManager::createCache_(bool startup) {

  const QString railosexe_ = QFileDialog::getOpenFileName(
      this, QFileDialog::tr("Locate") + QString(" Railway Operation Simulator"),
      QString(QStandardPaths::writableLocation(QStandardPaths::HomeLocation)),
      QFileDialog::tr("RailOS Exe (railway.exe RailOS64.exe RailOS32.exe)"));

  if (railosexe_.isNull()) {
    if (!startup)
      return;
    QMessageBox::critical(
        this, QMessageBox::tr("Missing RailOS Location"),
        QMessageBox::tr("Railway Operation Simulator executable location is "
                        "required, aborting."));
    QApplication::quit();
  }

  const auto exe_abs_path_{QFileInfo(railosexe_).absolutePath()};

  config_.railos_location = std::filesystem::path(exe_abs_path_.toStdString());

  const auto write_config_{config_.write()};

  if (!write_config_.has_value()) {
    QString error_msg_ = "Failed to write cache file. ";
    switch (write_config_.error().kind) {
    case railos_package_manager::ConfigurationError::InvalidOptionError:
      error_msg_ += "Invalid configuration option";
      if (write_config_.error().option.has_value()) {
        error_msg_ +=
            " '" +
            QString::fromStdString(write_config_.error().option.value()) + "'.";
      } else {
        error_msg_ += ".";
      }
      break;
    case railos_package_manager::ConfigurationError::NoWritableLocation:
      error_msg_ += "No writable location found for cache.";
      break;
    default:
      error_msg_ += "Unknown Error.";
    }
    QMessageBox::critical(this, QMessageBox::tr("Cache Write Failure"),
                          QMessageBox::tr(error_msg_.toStdString().c_str()));
    QApplication::quit();
  }
  QMessageBox::information(
      this, "Program Location written",
      "Wrote location information to '" +
          QString::fromStdString(write_config_.value().string()));
}
void PkgManager::loadCache() {

  const QVector<QString> railos_binaries_{"railway.exe", "RailOS64.exe",
                                          "RailOS32.exe"};

  const auto read_cfg_{config_.read()};
  if (!read_cfg_.has_value()) {
    QMessageBox::critical(this, QMessageBox::tr("Cache Read Failure"),
                          QMessageBox::tr("Failed to open cache file."));
    QApplication::quit();
  }
  if (!config_.railos_location.has_value()) {
    createCache_(true);
    if (!config_.railos_location.has_value()) {
      QMessageBox::critical(
          this, QMessageBox::tr("Railway Operation Simulator EXE unset"),
          QMessageBox::tr("Cannot load package manager without setting Railway "
                          "Operation Simulator executable path"));
      QApplication::quit();
    }
  }
}
void PkgManager::populateTable_() {
  const QList<QList<QTableWidgetItem *>> table_items_ = getTableInfo_();
  installed_pkg_view_->setRowCount(0);
  installed_pkg_view_->setRowCount(table_items_.size());
  for (int i{0}; i < table_items_.size(); ++i) {
    for (int j{0}; j < table_items_[i].size(); ++j) {
      installed_pkg_view_->setItem(i, j, table_items_[i][j]);
    }
  }
  installed_pkg_view_->update();
  update();
}

void PkgManager::on_AdvancedCheckBoxClicked() {
  buttons_["github"]->setVisible(advanced_select_->isChecked());
  buttons_["github"]->setEnabled(advanced_select_->isChecked());
  buttons_["edit"]->setVisible(advanced_select_->isChecked());
  buttons_["edit"]->setEnabled(advanced_select_->isChecked());
  buttons_["railospath"]->setVisible(advanced_select_->isChecked());
  buttons_["railospath"]->setEnabled(advanced_select_->isChecked());
  buttons_["open_railos_dir"]->setVisible(advanced_select_->isChecked());
  buttons_["open_railos_dir"]->setEnabled(advanced_select_->isChecked());
}
void RailOSPkgManager::PkgManager::on_GitHubClicked() { url_form_->show(); }

void RailOSPkgManager::PkgManager::on_GitHubOkClicked() {
  const QString path_ = url_entry_->currentText();
  const QString branch_ = branch_entry_->text();
  url_form_->close();
  std::smatch match_;
  const std::regex semantic_version("v[0-9]+\\.[0-9]+\\.[0-9]+");
  const std::string branch_str = branch_.toStdString();
  bool is_branch = true;
  QString type_{"branch"};
  if (std::regex_match(branch_str, match_, semantic_version)) {
    is_branch = false;
    type_ = "tag";
  }
  const auto fetch_gh_{railos_package_manager::install_github_project(
      path_.toStdString(), branch_.toStdString(),
      config_.railos_location.value(), is_branch)};
  if (!fetch_gh_.has_value()) {
    const QString error_msg_{"Failed to download '" + path_ + "' with " +
                             type_ + "' " + branch_ +
                             "':" + QString::fromStdString(fetch_gh_.error())};
    QMessageBox::critical(this,
                          QMessageBox::tr("Failed to Retrieve GitHub Project"),
                          QMessageBox::tr(error_msg_.toStdString().c_str()));
    return;
  }
  populateTable_();
}
void PkgManager::clearPackageForm_() {
  for (const auto &[label, entry] : package_form_entry_) {
    if (label == "version")
      continue; // Keep default version in form
    entry->clear();
  }
}

void PkgManager::buildPackageForm_() {

  const int window_x_ = this->geometry().x() + this->width() / 4;
  const int window_y_ = this->geometry().y() + this->height() / 4;

  const auto today_utc =
      floor<std::chrono::days>(std::chrono::system_clock::now());
  const auto ymd_utc = std::chrono::year_month_day{today_utc};
  int utc_year = static_cast<int>(ymd_utc.year());

  year_box_->clear();
  year_box_->setMinimum(1800);
  year_box_->setMaximum(2200);
  year_box_->setValue(utc_year);

  for (std::map<std::string, std::string>::const_iterator it =
           RailOSTools::COUNTRY_CODES.begin();
       it != RailOSTools::COUNTRY_CODES.end(); it++) {
    country_code_->addItem(QString::fromStdString(it->first));
  }

  country_code_->setCurrentText("GB");

  buttons_["confirm_create"] =
      new QPushButton(QPushButton::tr("Ok"), package_form_);
  buttons_["confirm_cancel"] =
      new QPushButton(QPushButton::tr("Cancel"), package_form_);
  buttons_["browse_rly"] =
      new QPushButton(QPushButton::tr("..."), package_form_);
  buttons_["browse_ttb"] =
      new QPushButton(QPushButton::tr("..."), package_form_);
  buttons_["browse_ssn"] =
      new QPushButton(QPushButton::tr("..."), package_form_);
  buttons_["browse_doc"] =
      new QPushButton(QPushButton::tr("..."), package_form_);
  buttons_["browse_img"] =
      new QPushButton(QPushButton::tr("..."), package_form_);
  buttons_["browse_graphic"] =
      new QPushButton(QPushButton::tr("..."), package_form_);

  connect(buttons_["confirm_cancel"], &QPushButton::clicked, this,
          &PkgManager::on_CreateCancelClicked);
  connect(buttons_["confirm_create"], &QPushButton::clicked, this,
          &PkgManager::on_CreateConfirmClicked);
  connect(buttons_["browse_rly"], &QPushButton::clicked, this,
          &PkgManager::on_BrowseRlyFilesClicked);
  connect(buttons_["browse_ttb"], &QPushButton::clicked, this,
          &PkgManager::on_BrowseTTBFilesClicked);
  connect(buttons_["browse_ssn"], &QPushButton::clicked, this,
          &PkgManager::on_BrowseSSNFilesClicked);
  connect(buttons_["browse_doc"], &QPushButton::clicked, this,
          &PkgManager::on_BrowseDocFilesClicked);
  connect(buttons_["browse_img"], &QPushButton::clicked, this,
          &PkgManager::on_BrowseImgFilesClicked);
  connect(buttons_["browse_graphic"], &QPushButton::clicked, this,
          &PkgManager::on_BrowseGraphicFilesClicked);

  package_form_->setGeometry(window_x_, window_y_, 700, 700);
  package_form_->setWindowTitle("Create Package");
  package_form_->hide();

  buttons_["confirm_create"]->move(package_form_->width() / 2 - 120,
                                   package_form_->height() - 40);
  buttons_["confirm_cancel"]->move(package_form_->width() / 2 + 30,
                                   package_form_->height() - 40);

  for (const auto &entry : package_form_entry_) {
    package_form_entry_[entry.first]->setFixedSize(
        300, package_form_entry_[entry.first]->height());
  }

  for (int i{0}; i < package_form_order_.size() - 1; ++i) {
    setTabOrder(package_form_entry_.at(package_form_order_[i]),
                package_form_entry_.at(package_form_order_[i + 1]));
  }

  setTabOrder(package_form_entry_.at(
                  package_form_order_[package_form_order_.size() - 1]),
              country_code_);
  setTabOrder(country_code_, factual_box_);
  setTabOrder(factual_box_, year_box_);

  int row_count_{1};

  for (const auto &key : package_form_order_) {
    package_form_entry_.at(key)->move(
        package_form_->width() - package_form_entry_.at(key)->width() -
            1.01 * buttons_["browse_rly"]->width(),
        row_count_ *
            (package_form_entry_.at(key)->height() + FORM_ENTRY_SEPARATION));
    package_form_labels_.at(key)->move(package_form_->width() / 11,
                                       package_form_entry_.at(key)->y());
    row_count_++;
  }

  package_form_entry_["version"]->setText("1.0.0");
  const std::unordered_map<QString, QString> browse_button_labels_{
      {"browse_rly", "rly_file_path"},
      {"browse_ttb", "ttb_file_paths"},
      {"browse_ssn", "ssn_file_paths"},
      {"browse_doc", "doc_file_paths"},
      {"browse_img", "img_file_paths"},
      {"browse_graphic", "graphic_file_paths"}};

  for (const auto &[button_key, box_key] : browse_button_labels_) {
    buttons_.at(button_key)
        ->move(package_form_->width() - buttons_.at(button_key)->width(),
               package_form_labels_.at(box_key)->y());
  }

  country_code_->move(
      package_form_->width() / 3,
      package_form_labels_.at(package_form_order_[11])->y() +
          package_form_labels_.at(package_form_order_[11])->height() +
          FORM_ENTRY_SEPARATION);

  country_code_label_->move(
      package_form_->width() / 11,
      package_form_labels_.at(package_form_order_[11])->y() +
          package_form_labels_.at(package_form_order_[11])->height() +
          FORM_ENTRY_SEPARATION);

  factual_box_->move(package_form_->width() / 3, country_code_->y() +
                                                     country_code_->height() +
                                                     FORM_ENTRY_SEPARATION);
  factual_box_label_->move(package_form_->width() / 11,
                           country_code_->y() + country_code_->height() +
                               FORM_ENTRY_SEPARATION);

  year_box_->move(package_form_->width() / 3, factual_box_->y() +
                                                  factual_box_->height() +
                                                  FORM_ENTRY_SEPARATION);

  year_box_label_->move(package_form_->width() / 11,
                        factual_box_->y() + factual_box_->height() +
                            FORM_ENTRY_SEPARATION);

  package_form_entry_["package_name"]->setMaxLength(100);
}

void PkgManager::on_BrowseRlyFilesClicked() {
  const QString rly_file_ = QFileDialog::getOpenFileName(
      this, QFileDialog::tr("Find Railway File"),
      QString(QDir(config_.railos_location.value()).filePath("Railways")),
      QFileDialog::tr("Railway Files (*.rly)"));
  if (rly_file_.isEmpty())
    return;
  package_form_entry_["rly_file_path"]->setText(rly_file_);
  package_form_entry_["rly_file_path"]->update();
}

void PkgManager::on_BrowseSSNFilesClicked() {
  QList<QString> ssn_file_paths_ = QFileDialog::getOpenFileNames(
      this, QFileDialog::tr("Find Session Files"),
      QString(QDir(config_.railos_location.value()).filePath("Sessions")),
      QFileDialog::tr("Session Files (*.ssn)"));
  if (ssn_file_paths_.isEmpty())
    return;
  package_form_entry_["ssn_file_paths"]->setText(ssn_file_paths_.join(","));
  package_form_entry_["ssn_file_paths"]->update();
}

void PkgManager::on_BrowseImgFilesClicked() {
  QList<QString> img_file_paths_ = QFileDialog::getOpenFileNames(
      this, QFileDialog::tr("Find Image Files"),
      QString(QDir(config_.railos_location.value()).filePath("Images")),
      QFileDialog::tr("Image Files (*.bmp *.png *.jpg *.pdf)"));
  if (img_file_paths_.isEmpty())
    return;
  package_form_entry_["img_file_paths"]->setText(img_file_paths_.join(","));
  package_form_entry_["img_file_paths"]->update();
}

void PkgManager::on_BrowseGraphicFilesClicked() {
  QList<QString> graphic_file_paths_ = QFileDialog::getOpenFileNames(
      this, QFileDialog::tr("Find Graphics Files"),
      QString(QDir(config_.railos_location.value()).filePath("Graphics")),
      QFileDialog::tr("Graphic Files (*.bmp *.png *.jpg)"));
  if (graphic_file_paths_.isEmpty())
    return;
  package_form_entry_["graphic_file_paths"]->setText(
      graphic_file_paths_.join(","));
  package_form_entry_["graphic_file_paths"]->update();
}

void PkgManager::on_BrowseTTBFilesClicked() {
  QList<QString> ttb_file_paths_ = QFileDialog::getOpenFileNames(
      this, QFileDialog::tr("Find Timetable Files"),
      QString(
          QDir(config_.railos_location.value()).filePath("Program timetables")),
      QFileDialog::tr("Timetable Files (*.ttb)"));
  if (ttb_file_paths_.isEmpty())
    return;
  package_form_entry_["ttb_file_paths"]->setText(ttb_file_paths_.join(","));
  package_form_entry_["ttb_file_paths"]->update();
}

void PkgManager::on_BrowseDocFilesClicked() {
  QList<QString> doc_file_paths_ = QFileDialog::getOpenFileNames(
      this, QFileDialog::tr("Find Documentation Files"),
      QString(QDir(config_.railos_location.value()).filePath("Documentation")),
      QFileDialog::tr("Documentation Files (*.pdf *.md)"));
  if (doc_file_paths_.isEmpty())
    return;
  package_form_entry_["doc_file_paths"]->setText(doc_file_paths_.join(","));
  package_form_entry_["doc_file_paths"]->update();
}

void PkgManager::on_UninstallButtonClicked() {
  QItemSelectionModel *select_ = installed_pkg_view_->selectionModel();
  if (!select_->hasSelection()) {
    return;
  }
  QModelIndexList selected_rows_ = select_->selectedRows();

  const int row_ = selected_rows_.at(0).row();
  const QString sha_ = installed_pkg_view_->item(row_, 3)->text();
  const auto remove_{
      railos_package_manager::uninstall(config_.railos_location.value()
                                            .parent_path()
                                            .lexically_normal()
                                            .make_preferred(),
                                        installed_.at(sha_.toStdString()))};

  if (!remove_.has_value()) {
    std::string error_msg_ = "Failed to remove ";
    switch (remove_.error().kind) {
    case railos_package_manager::FileRemovalError::GraphicFileFailed:
      error_msg_ += "graphic files.";
      break;
    case railos_package_manager::FileRemovalError::ImageFileFailed:
      error_msg_ += "image files.";
      break;
    case railos_package_manager::FileRemovalError::RailwayFileFailed:
      error_msg_ += "railway files.";
      break;
    case railos_package_manager::FileRemovalError::MetadataFileFailed:
      error_msg_ += "metadata file.";
      break;
    case railos_package_manager::FileRemovalError::TimetableFileFailed:
      error_msg_ += "timetable files.";
      break;
    case railos_package_manager::FileRemovalError::SessionFileFailed:
      error_msg_ += "session files.";
      break;
    default:
      break;
    };
    QMessageBox::critical(this, QMessageBox::tr("Failed to Uninstall Package"),
                          QMessageBox::tr(error_msg_.c_str()));
    return;
  }

  populateTable_();
}

void PkgManager::on_CreateButtonClicked() { package_form_->show(); }

void PkgManager::on_CreateCancelClicked() {
  clearPackageForm_();
  package_form_->hide();
}
void PkgManager::on_InstallButtonClicked() {
  const QString zip_file_ = QFileDialog::getOpenFileName(
      this, QFileDialog::tr("Open Zip Archive"),
      QString(QStandardPaths::writableLocation(QStandardPaths::HomeLocation)),
      QFileDialog::tr("Packages (*.zip)"));
  if (zip_file_.isEmpty())
    return;

  const auto install_{railos_package_manager::install_local_project(
      std::filesystem::path(zip_file_.toStdString()),
      config_.railos_location.value())};

  if (!install_.has_value()) {

    QMessageBox::critical(this, QMessageBox::tr("Failed to Install Package"),
                          QMessageBox::tr(install_.error().c_str()));
    return;
  }

  populateTable_();
}

void PkgManager::on_GitHubCancelClicked() {
  url_entry_->clear();
  url_form_->hide();
}

void PkgManager::on_CreateConfirmClicked() {
  std::unordered_map<QString, QString> data_;
  try {
    data_ = checkPackageForm_();
  } catch (const std::invalid_argument &) {
    return;
  }
  railos_package_manager::Project project_;

  try {
    project_.setName(data_["package_name"].toStdString());
    project_.setAuthor(data_["author"].toStdString());
    project_.setCountryCode(data_["country_code"].toStdString());
    project_.setDisplayName(data_["display_name"].toStdString());
    project_.setFactual(data_["factual"] == "true");
    project_.setYear(data_["year"].toInt());
    project_.setVersion(data_["version"].toStdString());
    project_.setDescription(data_["description"].toStdString());
  } catch (std::exception &e) {
    QMessageBox::critical(
        this, QMessageBox::tr("Metadata Creation Failed"),
        QMessageBox::tr(
            (std::string("Failed to create package metadata: ") + e.what())
                .c_str()));

    return;
  }

  try {
    project_.rly_src_file =
        std::filesystem::path(data_["rly_file_path"].toStdString())
            .lexically_normal()
            .make_preferred();
  } catch (const std::runtime_error &) {
    return;
  }

  QList<QString> ttb_files_ = data_["ttb_file_paths"].split(",");
  QList<QString> doc_files_ = data_["doc_file_paths"].split(",");
  QList<QString> img_files_ = data_["img_file_paths"].split(",");

  if (!data_["ssn_file_paths"].isEmpty()) {
    QList<QString> ssn_files_ = data_["ssn_file_paths"].split(",");
    try {
      for (const QString &ssn_file : ssn_files_) {
        const std::filesystem::path ssn_file_path_{
            std::filesystem::path{ssn_file.toStdString()}
                .lexically_normal()
                .make_preferred()};
        if (std::find(project_.ssn_src_files.begin(),
                      project_.ssn_src_files.end(),
                      ssn_file_path_) != project_.ssn_src_files.end()) {
          continue;
        }
        project_.ssn_src_files.push_back(ssn_file_path_);
      }
    } catch (const std::runtime_error &) {
      return;
    }
  }

  if (!data_["graphic_file_paths"].isEmpty()) {
    QList<QString> graphic_files_ = data_["graphic_files_paths"].split(",");
    for (const QString &graphic_file : graphic_files_) {
      const std::filesystem::path graphic_file_path_{
          std::filesystem::path{graphic_file.toStdString()}
              .lexically_normal()
              .make_preferred()};
      project_.graphic_src_files.push_back(graphic_file_path_);
    }
  }

  if (!data_["contributors"].isEmpty()) {
    QList<QString> contribs_ = data_["contributors"].split(",");
    for (const QString &contrib : contribs_) {
      project_.addContributor(contrib.toStdString());
    }
  }

  for (const QString &ttb_file : ttb_files_) {
    const std::filesystem::path ttb_file_path_{
        std::filesystem::path{ttb_file.toStdString()}
            .lexically_normal()
            .make_preferred()};
    project_.ttb_src_files.push_back(ttb_file_path_);
  }

  for (const QString &doc_file : doc_files_) {
    const std::filesystem::path doc_file_path_{
        std::filesystem::path{doc_file.toStdString()}
            .lexically_normal()
            .make_preferred()};
    project_.doc_src_files.push_back(doc_file_path_);
  }

  for (const QString &img_file : img_files_) {
    const std::filesystem::path img_file_path_{
        std::filesystem::path{img_file.toStdString()}
            .lexically_normal()
            .make_preferred()};
    project_.img_src_files.push_back(img_file_path_);
  }

  const std::filesystem::path &package_outdir_{config_.railos_location.value() /
                                               "Packages"};

  std::error_code file_error_;
  if (!std::filesystem::exists(package_outdir_)) {
    std::filesystem::create_directories(package_outdir_, file_error_);
  }

  if (file_error_) {
    QMessageBox::critical(
        this, QMessageBox::tr("Package Directory Creation Failed"),
        QMessageBox::tr(
            ("Failed to create package output directory at '" +
             package_outdir_.lexically_normal().make_preferred().string() +
             "': " + file_error_.message())
                .c_str()));
    return;
  }

  // Define zip file name as the rly file prefix with zip suffix
  std::stringstream ss_;
  ss_ << project_.rly_src_file.stem().string();
  ss_ << "_";
  ss_ << project_.version().major;
  ss_ << "_";
  ss_ << project_.version().minor;
  ss_ << "_";
  ss_ << project_.version().patch;
  ss_ << ".zip";

  const std::filesystem::path &out_zip_ = package_outdir_ / ss_.str();

  const auto gen_package_{
      project_.create_package(out_zip_.lexically_normal().make_preferred())};

  if (!gen_package_.has_value()) {
    QMessageBox::critical(
        this, QMessageBox::tr("Package Creation Failed"),
        QMessageBox::tr(("Failed to create package for '" + project_.name() +
                         "': " + gen_package_.error())
                            .c_str()));
    return;
  }

  QMessageBox::information(
      this, QMessageBox::tr("Saved Package"),
      QMessageBox::tr(
          ("Package written to '" + gen_package_.value().string() + "'.")
              .c_str()));

  project_ = railos_package_manager::Project{};

  package_form_->close();
  clearPackageForm_();
  populateTable_();
}

std::unordered_map<QString, QString> PkgManager::checkPackageForm_() {
  std::unordered_map<QString, QString> data_;
  for (const auto &[label, entry] : package_form_entry_) {
    // Session files are not mandatory
    if (label == "ssn_file_paths")
      continue;

    // Contributor list not mandatory
    if (label == "contributors")
      continue;

    // Graphic files are optional
    if (label == "graphic_file_paths")
      continue;

    if (entry->text().isEmpty()) {
      const QString err_ =
          QString("Package is missing required information '") +
          QString(label) + QString("'.");
      QMessageBox::critical(this, QMessageBox::tr("Incomplete Package"),
                            QMessageBox::tr(err_.toStdString().c_str()));
      throw std::invalid_argument("Invalid package data");
    }
  }
  for (const auto &[label, entry] : package_form_entry_) {
    data_[label] = entry->text();
  }
  data_["factual"] = (factual_box_->isChecked()) ? "true" : "false";
  data_["year"] = QString::number(year_box_->value());
  data_["country_code"] = country_code_->currentText();

  return data_;
}
void PkgManager::on_RailOSPathClicked() { createCache_(false); }

void PkgManager::on_RailOSDirOpenClicked() {
  QDesktopServices::openUrl(QUrl::fromLocalFile(
      QString::fromStdWString(config_.railos_location->wstring())));
}
void PkgManager::on_RailOSLaunchClicked() {
  const std::filesystem::path railos_64_{config_.railos_location.value() /
                                         "RailOS64.exe"},
      railos_32_{config_.railos_location.value() / "RailOS32.exe"},
      railos_{config_.railos_location.value() / "railway.exe"};

  std::filesystem::path railos_exe_{railos_64_.lexically_normal()};

  if (std::filesystem::exists(railos_32_)) {
    railos_exe_ = railos_32_;
  }
  if (std::filesystem::exists(railos_)) {
    railos_exe_ = railos_;
  }
  qDebug() << "Launch: " << railos_exe_.string();
  if (!std::filesystem::exists(railos_exe_)) {
    QMessageBox::critical(
        this, QMessageBox::tr("RailOS executable not found"),
        QMessageBox::tr(
            (std::string("Failed to locate a valid RailOS executable at '") +
             (config_.railos_location.value()).string() + "'.")
                .c_str()));
  }

  QProcess::startDetached(QString::fromStdWString(railos_exe_.wstring()));
}

void PkgManager::on_GitHubDropdownSelect(const QString &text) {
  const auto proj_{text.split('/')};
  if (proj_.size() != 2) {
    branch_entry_->setText("main");
    return;
  }
  if (github_repositories_.contains(proj_[1].toStdString())) {
    branch_entry_->setText(QString::fromStdString(
        github_repositories_.at(proj_[1].toStdString())));
  }
}

void PkgManager::on_EditProjectClicked() {
  const QString metadata_file_ = QFileDialog::getOpenFileName(
      this, QFileDialog::tr("Locate") + QString(" Metadata File"),
      QString::fromStdString(
          (config_.railos_location.value() / "Metadata").string()),
      QFileDialog::tr("Metadata File (*.toml)"));

  if (!std::filesystem::exists(metadata_file_.toStdString())) {
    QMessageBox::critical(
        this, QMessageBox::tr("Failed to Open Metadata"),
        QMessageBox::tr(
            ("Could not open file '" + metadata_file_ + "', file not found.")
                .toStdString()
                .c_str()));
    return;
  }

  const auto project_ = railos_package_manager::load_project(
      config_.railos_location.value(),
      std::filesystem::path(metadata_file_.toStdString())
          .lexically_normal()
          .make_preferred(),
      false);

  if (!project_.has_value()) {
    QMessageBox::critical(
        this, QMessageBox::tr("Failed to Load Project"),
        QMessageBox::tr(("Could not load project from '" + metadata_file_ +
                         "': " + QString::fromStdString(project_.error()) + ".")
                            .toStdString()
                            .c_str()));
    return;
  }

  package_form_entry_.at("package_name")
      ->setText(QString::fromStdString(project_->name()));
  package_form_entry_.at("description")
      ->setText(QString::fromStdString(project_->description()));
  package_form_entry_.at("display_name")
      ->setText(QString::fromStdString(project_->display_name()));
  package_form_entry_.at("author")->setText(
      QString::fromStdString(project_->author()));
  package_form_entry_.at("rly_file_path")
      ->setText(QString::fromStdString(
          project_->rly_src_file.lexically_normal().make_preferred().string()));

  std::string ttb_file_str_;

  for (const auto ttb_file : project_->ttb_src_files) {
    ttb_file_str_ += ttb_file.lexically_normal().make_preferred().string();
    ttb_file_str_ += ",";
  }
  if (!ttb_file_str_.empty()) {
    ttb_file_str_ = ttb_file_str_.substr(0, ttb_file_str_.size() - 1);
  }
  package_form_entry_.at("ttb_file_paths")
      ->setText(QString::fromStdString(ttb_file_str_));
  std::string ssn_file_str_;

  for (const auto ssn_file : project_->ssn_src_files) {
    ssn_file_str_ += ssn_file.lexically_normal().make_preferred().string();
    ssn_file_str_ += ",";
  }
  if (!ssn_file_str_.empty()) {
    ssn_file_str_ = ssn_file_str_.substr(0, ssn_file_str_.size() - 1);
  }
  package_form_entry_.at("ssn_file_paths")
      ->setText(QString::fromStdString(ssn_file_str_));
  std::string doc_file_str_;

  for (const auto doc_file : project_->doc_src_files) {
    doc_file_str_ += doc_file.lexically_normal().make_preferred().string();
    doc_file_str_ += ",";
  }
  if (!doc_file_str_.empty()) {
    doc_file_str_ = doc_file_str_.substr(0, doc_file_str_.size() - 1);
  }
  package_form_entry_.at("doc_file_paths")
      ->setText(QString::fromStdString(doc_file_str_));

  std::string img_file_str_;

  for (const auto img_file : project_->img_src_files) {
    img_file_str_ += img_file.lexically_normal().make_preferred().string();
    img_file_str_ += ",";
  }
  if (!img_file_str_.empty()) {
    img_file_str_ = img_file_str_.substr(0, img_file_str_.size() - 1);
  }
  package_form_entry_.at("img_file_paths")
      ->setText(QString::fromStdString(img_file_str_));

  std::string graphic_file_str_;

  for (const auto graphic_file : project_->graphic_src_files) {
    graphic_file_str_ +=
        graphic_file.lexically_normal().make_preferred().string();
    graphic_file_str_ += ",";
  }
  if (!graphic_file_str_.empty()) {
    graphic_file_str_ =
        graphic_file_str_.substr(0, graphic_file_str_.size() - 1);
  }
  package_form_entry_.at("graphic_file_paths")
      ->setText(QString::fromStdString(graphic_file_str_));

  std::string contributors_str_;

  for (const auto contributor : project_->contributors()) {
    contributors_str_ += contributor;
    contributors_str_ += ",";
  }
  if (!contributors_str_.empty()) {
    contributors_str_ =
        contributors_str_.substr(0, contributors_str_.size() - 1);
  }
  package_form_entry_.at("contributors")
      ->setText(QString::fromStdString(contributors_str_));

  if (project_->year() > 0) {
    year_box_->setValue(project_->year());
  }

  factual_box_->setChecked(project_->factual());

  package_form_->show();
}

}; // namespace RailOSPkgManager
