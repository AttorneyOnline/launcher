#include "options.h"
#include "ui_options.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QSettings>
#include <QtDebug>

const std::map<const QString, const QVariant> Options::defaultOptions = {
    {"path", "."},
    {"repos/program", "https://aao-dl.b-cdn.net/jsons/program_${os}_${arch}.json"},
    {"repos/assets", "https://aao-dl.b-cdn.net/jsons/assets.json"},
    {"repos/program/aos", "https://aao-dl.b-cdn.net/jsons/program_${os}_${arch}_aos.json"},
    {"repos/assets/aos", "https://aao-dl.b-cdn.net/jsons/assets_aos.json"},
    {"repos/program/staging", "https://aao-dl.b-cdn.net/jsons/staging_${os}_${arch}.json"},
    {"repos/assets/staging", "https://aao-dl.b-cdn.net/jsons/assets-staging.json"},
    {"aosMode", false},
    {"stagingMode", false},
    {"checkOnLaunch", Qt::CheckState::Checked},
    {"version", APP_VERSION}
};

template <typename T>
const T Options::getOption(const QSettings &settings, const QString &option) {
    return settings.value(option, defaultOptions.at(option)).value<T>();
}

template const QString Options::getOption<QString>(const QSettings &settings, const QString &option);

QDir Options::getInstallPath(const QSettings &settings) {
    return QDir(getOption<QString>(settings, "path"));
}

const QString Options::getRepositoryUrl(const QSettings &settings, const QString &repo) {
    const QString settingName = "repos/" + repo;
    QString repoUrl;

    if (settings.contains(settingName)) {
        repoUrl = getOption<QString>(settings, settingName);
    } else if (settings.value("stagingMode", false).toBool()) {
        repoUrl = defaultOptions.at(settingName + "/staging").toString();
    } else if (settings.value("aosMode", false).toBool()) {
        repoUrl = defaultOptions.at(settingName + "/aos").toString();
    } else {
        repoUrl = getOption<QString>(settings, settingName);
    }

    // OSes of interest: winnt, darwin, linux
    repoUrl.replace("${os}", QSysInfo::kernelType());

    // Architectures of interest: i386, x86_64
    repoUrl.replace("${arch}", QSysInfo::currentCpuArchitecture());

    return repoUrl;
}

Options::Options(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Options) {
    ui->setupUi(this);

    QSettings settings;
    ui->tbInstallPath->setText(settings.value("path").toString());
    // ui->tbInstallPath->setPlaceholderText(defaultOptions.at("path").toString());

    ui->tbProgramRepo->setText(settings.value("repos/program").toString());
    ui->tbAssetRepo->setText(settings.value("repos/assets").toString());

    const bool stagingMode = settings.value("stagingMode", false).toBool();
    ui->cbStagingMode->setChecked(stagingMode);
    ui->cbAosMode->setChecked(!stagingMode && settings.value("aosMode", false).toBool());
    const auto updatePlaceholders = [this]() {
        const QString suffix = ui->cbStagingMode->isChecked() ? "/staging"
                : ui->cbAosMode->isChecked() ? "/aos" : "";
        ui->tbProgramRepo->setPlaceholderText(defaultOptions.at("repos/program" + suffix).toString());
        ui->tbAssetRepo->setPlaceholderText(defaultOptions.at("repos/assets" + suffix).toString());
    };
    connect(ui->cbAosMode, &QCheckBox::toggled, this,
            [this, updatePlaceholders](bool checked) {
                if (checked) ui->cbStagingMode->setChecked(false);
                updatePlaceholders();
            });
    connect(ui->cbStagingMode, &QCheckBox::toggled, this,
            [this, updatePlaceholders](bool checked) {
                if (checked) ui->cbAosMode->setChecked(false);
                updatePlaceholders();
            });
    updatePlaceholders();
    ui->cbCheckForUpdatesOnLaunch->setCheckState(settings.value("checkOnLaunch", Qt::CheckState::Checked)
                                                 .value<Qt::CheckState>());
}

Options::~Options() {
    delete ui;
}

void Options::on_btnBrowseInstallPath_clicked() {
    QString path = QFileDialog::getExistingDirectory(this, tr("Browse Install Path"));
    if (path != "") {
        ui->tbInstallPath->setText(path);
    }
}

void Options::accept() {
    QSettings settings;
    const std::map<QString, QVariant> options = {
        {"path", ui->tbInstallPath->text()},
        {"repos/program", ui->tbProgramRepo->text()},
        {"repos/assets", ui->tbAssetRepo->text()},
        {"aosMode", ui->cbAosMode->isChecked()},
        {"stagingMode", ui->cbStagingMode->isChecked()},
        {"checkOnLaunch", ui->cbCheckForUpdatesOnLaunch->checkState()}
    };
    for (const auto &option : options) {
        if (option.second == "") {
            settings.remove(option.first);
        } else {
            settings.setValue(option.first, option.second);
        }
    }
    qDebug() << "Wrote settings to" << settings.fileName();
    done(QDialog::Accepted);
}
