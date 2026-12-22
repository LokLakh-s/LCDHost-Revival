/*
  Copyright (c) 2009-2016 Johan Lindh <johan@linkdata.se>

  This file is part of LCDHost.

  LCDHost is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  LCDHost is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with LCDHost.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <QDate>
#include <QSettings>
#include <QFile>
#include <QApplication>
#include <QScreen>

#include "LCDHost.h"
#include "AppWelcomeDialog.h"
#include "AppUpdateCheck.h"
#include "ui_AppWelcomeDialog.h"

AppWelcomeDialog::AppWelcomeDialog(QWidget *parent) :
    QDialog(parent, Qt::Dialog | Qt::WindowStaysOnTopHint),
    ui(new Ui::AppWelcomeDialog)
{
    QString versionText;
    QSettings settings;
    setModal(true);
    setWindowTitle( tr("Welcome") );
    setAttribute( Qt::WA_DeleteOnClose, true );
    ui->setupUi(this);
    versionText = QString("LCDHost version %1").arg(VERSION);
    ui->versionLabel->setText( versionText );

    QString text =
            "<html><head></head><body>"
            "<p align=\"center\"><h2>Thank you for using LCDHost!</h2></p>"
            "<p align=\"justify\">LCDHost is free software. If you need help or find a bug, "
            "please open an issue on <a href=\"https://github.com/LokLakh-s/LCDHost-Revival\">GitHub</a>.</p></body></html>";

    QFile whatsnew(":/lcdhost/whatsnew.html");
    if( whatsnew.open(QIODevice::ReadOnly) )
    {
        text = QString::fromLatin1(whatsnew.readAll());
        whatsnew.close();
    }

    ui->welcomeText->setText(text);
    ui->welcomeText->setTextFormat(Qt::RichText);
    ui->welcomeText->setOpenExternalLinks(true);

    ui->dontShowAgainCheckBox->setChecked( settings.value("dontShowWelcome",false).toBool() );
    ui->checkUpdatesCheckBox->setChecked( AppUpdateCheck::enabled() );
    adjustSize();
    move( QGuiApplication::primaryScreen()->availableGeometry().center() -
          rect().center() );
    show();
}

AppWelcomeDialog::~AppWelcomeDialog()
{
    delete ui;
}

void AppWelcomeDialog::changeEvent(QEvent *e)
{
    QDialog::changeEvent(e);
    switch (e->type())
    {
    case QEvent::LanguageChange:
        ui->retranslateUi(this);
        break;
    default:
        break;
    }
}

void AppWelcomeDialog::on_okButton_clicked()
{
    close();
}

void AppWelcomeDialog::on_checkUpdatesCheckBox_toggled(bool on)
{
    AppUpdateCheck::setEnabled(on);
}

void AppWelcomeDialog::on_dontShowAgainCheckBox_stateChanged(int state)
{
    QSettings settings;
    settings.setValue( "dontShowWelcome", state == Qt::Checked );
    return;
}
