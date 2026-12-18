/*! **************************************************************************
 * @file railos_pkgmanager .hxx
 * @author K. Zarebski
 * @date 2026-12-12
 * @brief Main application definition file
 *
 * This file contains code for the construction of the main GUI application
 * which forms the central interface for the install/uninstall and creation
 * of padckages for Railway Operation Simulator
 *
 ****************************************************************************/
#pragma once

#include "railostools/metadata.hxx"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QWidget>
#include <chrono>
#include <expected>
#include <filesystem>
#include <memory>
#include <optional>
#include <regex>
#include <stdexcept>
#include <system_error>
#include <unordered_map>

#include "railospkg/packager.hxx"
#include <railospkg/configuration.hxx>
#include <railospkg/github.hxx>
#include <railospkg/system.hxx>

#ifndef RAILOS_PKG_MANAGER_VERSION
#error "Verion not specified"
#endif

/*! **********************************************************************
 * @namespace RailOSPkgManager
 * @brief Contains all methods and classes relating to the
 * RailOSPkgManager::PkgManager
 ************************************************************************/
namespace RailOSPkgManager {
inline const QString APPLICATION_TITLE =
    "Railway Operation Simulator Package Manager v" +
    QString(RAILOS_PKG_MANAGER_VERSION);

inline const QList<QString> COLUMN_HEADERS{"Name", "Version", "Author", "SHA"};
inline const QFont FONT_TYPE{"Arial"};
inline constexpr int WINDOW_WIDTH{600};
inline constexpr int WINDOW_HEIGHT{520};
inline constexpr int TABLE_NCOLS{4};
inline constexpr int BUTTON_WIDTH{180};
inline constexpr int BUTTON_HEIGHT{30};
inline constexpr int TABLE_OFFSET_X{20};
inline constexpr int TABLE_OFFSET_Y{45};
inline constexpr int FORM_ENTRY_SEPARATION{10};
inline constexpr int TABLE_WIDTH{WINDOW_WIDTH - 2 * TABLE_OFFSET_X};
inline constexpr int TABLE_HEIGHT{330};
inline constexpr std::array<int, 4> COLUMN_WIDTHS{
    2 * TABLE_WIDTH / TABLE_NCOLS,
    static_cast<int>(0.5 * TABLE_WIDTH / TABLE_NCOLS),
    static_cast<int>(0.5 * TABLE_WIDTH / TABLE_NCOLS),
    TABLE_WIDTH / TABLE_NCOLS};

/*! **********************************************************************
 * @class PkgManager
 * @brief Constructs the main GUI interface for the package manager
 *
 * Creates the windows and widgets with which the user interacts acting
 * as the central interface for the install/uninstall and creation of
 * packages. GUI is built using Qt widgets consisting of Buttons,
 * Text Entry objects and windows
 * **********************************************************************/
class PkgManager : public QWidget {
  Q_OBJECT

private:
  QComboBox *country_code_select_{nullptr};
  QCheckBox *factual_select_{nullptr};
  QCheckBox *advanced_select_{new QCheckBox("Advanced", this)};
  QTableWidget *installed_pkg_view_{new QTableWidget(0, TABLE_NCOLS, this)};
  railos_package_manager::Configuration config_;
  QWidget *url_form_ = new QWidget(this, Qt::Tool);
  QWidget *package_form_ = new QWidget(this, Qt::Tool);
  QLabel *info_label_{new QLabel("Installed Packages", this)};
  QLabel *url_label_{new QLabel(
      "Enter GitHub project in the form 'user/repository'", url_form_)};
  QLabel *branch_label_{new QLabel("Tag / Branch", url_form_)};
  QLabel *factual_box_label_{new QLabel{"Factual", package_form_}};
  QCheckBox *factual_box_{new QCheckBox{package_form_}};
  QLabel *year_box_label_{new QLabel{"Year", package_form_}};
  QLabel *country_code_label_{new QLabel{"Country Code", package_form_}};
  QSpinBox *year_box_{new QSpinBox{package_form_}};
  QComboBox *country_code_{new QComboBox{package_form_}};
  QLineEdit *branch_entry_{nullptr};
  QComboBox *url_entry_{nullptr};
  std::map<std::string, std::string> github_repositories_;
  const std::array<QString, 12> package_form_order_{
      "package_name",   "version",        "author",
      "description",    "display_name",   "contributors",
      "rly_file_path",  "ttb_file_paths", "ssn_file_paths",
      "doc_file_paths", "img_file_paths", "graphic_file_paths",

  };
  std::unordered_map<std::string, RailOSTools::Metadata> installed_;
  std::unordered_map<QString, QLineEdit *> package_form_entry_{
      {"package_name", new QLineEdit(package_form_)},
      {"version", new QLineEdit(package_form_)},
      {"author", new QLineEdit(package_form_)},
      {"description", new QLineEdit(package_form_)},
      {"display_name", new QLineEdit(package_form_)},
      {"contributors", new QLineEdit(package_form_)},
      {"rly_file_path", new QLineEdit(package_form_)},
      {"ttb_file_paths", new QLineEdit(package_form_)},
      {"ssn_file_paths", new QLineEdit(package_form_)},
      {"doc_file_paths", new QLineEdit(package_form_)},
      {"img_file_paths", new QLineEdit(package_form_)},
      {"graphic_file_paths", new QLineEdit(package_form_)}};
  const std::unordered_map<QString, QLabel *> package_form_labels_{
      {"package_name", new QLabel("Name of package", package_form_)},
      {"version", new QLabel("Semantic version (x.y.z)", package_form_)},
      {"author", new QLabel("Author", package_form_)},
      {"description", new QLabel("Description", package_form_)},
      {"display_name", new QLabel("Display name/Title", package_form_)},
      {"contributors", new QLabel("Contributors", package_form_)},
      {"rly_file_path", new QLabel("Railway file (*.rly)", package_form_)},
      {"ttb_file_paths", new QLabel("Timetable files (*.ttb)", package_form_)},
      {"ssn_file_paths", new QLabel("Session files (*.ssn)", package_form_)},
      {"doc_file_paths",
       new QLabel("Documentation files (*.pdf,*.md)", package_form_)},
      {"img_file_paths", new QLabel("Image files", package_form_)},
      {"graphic_file_paths", new QLabel("Graphics files", package_form_)}};
  std::unordered_map<QString, QPushButton *> buttons_{
      {"install", new QPushButton(QPushButton::tr("Install Package"), this)},
      {"create", new QPushButton(QPushButton::tr("Create Package"), this)},
      {"uninstall",
       new QPushButton(QPushButton::tr("Uninstall Package"), this)},
      {"github", new QPushButton(QPushButton::tr("GitHub"), this)},
      {"railospath", new QPushButton(QPushButton::tr("Set RailOS"), this)},
      {"open_railos_dir",
       new QPushButton(QPushButton::tr("Open RailOS Folder"), this)},
      {"launch_railos",
       new QPushButton(QPushButton::tr("Launch RailOS"), this)},
      {"edit", new QPushButton(QPushButton::tr("Edit Package"), this)}};

  QList<QList<QTableWidgetItem *>> getTableInfo_();

  /*! **************************************************************************
   * @brief Populate the table display with all installed packages
   * **************************************************************************/
  void populateTable_();

  /*! **************************************************************************
   * @brief Construct the package creation form for metadata entry
   * **************************************************************************/
  void buildPackageForm_();

  /*! **************************************************************************
   * @brief Construct the GitHub project form for zip retrieval
   * **************************************************************************/
  void buildURLForm_();

  /*! **************************************************************************
   * @brief Wipe all inputs from the package creation form
   * **************************************************************************/
  void clearPackageForm_();

  /*! **************************************************************************
   * @brief Validate information provided in the package creation form
   *
   * @return A mapping of the recorded form information
   * **************************************************************************/
  std::unordered_map<QString, QString> checkPackageForm_();

  /*! **************************************************************************
   * @brief Locate the RailOS installation on the local system and cache it
   *
   * Opens a user dialog requesting the location of the binary on the system
   * and stores the location for future use.
   *
   * @param startup whether this is called at program opening
   * **************************************************************************/
  void createCache_(bool startup);

  void loadCache();
private slots:
  /*! **************************************************************************
   * @brief Action associated with the clicking advanced options checkbox
   * **************************************************************************/
  void on_AdvancedCheckBoxClicked();

  /*! **************************************************************************
   * @brief Action associated with the "GitHub" button
   * **************************************************************************/
  void on_GitHubClicked();

  /*! **************************************************************************
   * @brief Action associated with the "GitHub/Ok" button
   * **************************************************************************/
  void on_GitHubOkClicked();

  /*! **************************************************************************
   * @brief Action associated with the "GitHub/Cancel" button
   * **************************************************************************/
  void on_GitHubCancelClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/Cancel" button
   * **************************************************************************/
  void on_CreateCancelClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/RLY Browse" button
   * **************************************************************************/
  void on_BrowseRlyFilesClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/TTB Browse" button
   * **************************************************************************/
  void on_BrowseTTBFilesClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/SSN Browse" button
   * **************************************************************************/
  void on_BrowseSSNFilesClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/Docs Browse" button
   * **************************************************************************/
  void on_BrowseDocFilesClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/Imgs Browse" button
   * **************************************************************************/
  void on_BrowseImgFilesClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/Graphics Browse" button
   * **************************************************************************/
  void on_BrowseGraphicFilesClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Install Package" button
   * **************************************************************************/
  void on_InstallButtonClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Uninstall Package" button
   * **************************************************************************/
  void on_UninstallButtonClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package" button
   * **************************************************************************/
  void on_CreateButtonClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Create Package/Confirm" button
   * **************************************************************************/
  void on_CreateConfirmClicked();

  /*! **************************************************************************
   * @brief Action associated with the "RailOS Path" button
   * **************************************************************************/
  void on_RailOSPathClicked();

  /*! **************************************************************************
   * @brief Action associated with the "RailOS Directory Open" button
   * **************************************************************************/
  void on_RailOSDirOpenClicked();

  /*! **************************************************************************
   * @brief Action associated with the "RailOS Launch" button
   * **************************************************************************/
  void on_RailOSLaunchClicked();

  /*! **************************************************************************
   * @brief Action associated with the "Edit Project" button
   * **************************************************************************/
  void on_EditProjectClicked();

  /*! **************************************************************************
   * @brief Action when GitHub repo browse selection changed
   * **************************************************************************/
  void on_GitHubDropdownSelect(const QString &text);

public:
  PkgManager();
  ~PkgManager() = default;
};
}; // namespace RailOSPkgManager
