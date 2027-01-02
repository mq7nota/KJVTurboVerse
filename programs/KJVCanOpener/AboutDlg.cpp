/****************************************************************************
**
** Copyright (C) 2012-2025 Donna Whisnant, a.k.a. Dewtronics.
** Contact: http://www.dewtronics.com/
**
** This file is part of the KJVCanOpener Application as originally written
** and developed for Bethel Church, Festus, MO.
**
** GNU General Public License Usage
** This file may be used under the terms of the GNU General Public License
** version 3.0 as published by the Free Software Foundation and appearing
** in the file gpl-3.0.txt included in the packaging of this file. Please
** review the following information to ensure the GNU General Public License
** version 3.0 requirements will be met:
** http://www.gnu.org/copyleft/gpl.html.
**
** Other Usage
** Alternatively, this file may be used in accordance with the terms and
** conditions contained in a signed written agreement between you and
** Dewtronics.
**
****************************************************************************/

#include "AboutDlg.h"

#if QT_VERSION >= 0x050000
#include "version.h"
#else
#include "version-487.h"
#endif

#include <QApplication>
#include <QDialogButtonBox>
#include <QFile>
#include <QPixmap>
#include <QPushButton>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>

// ============================================================================

CAboutDlg::CAboutDlg(QWidget *parent) :
	QDialog(parent, Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint)
{
	ui.setupUi(this);

#ifdef USE_ASYNC_DIALOGS
	setAttribute(Qt::WA_DeleteOnClose);
#endif

	QPushButton *pLicenseButton = ui.buttonBox->addButton(tr("Copyright and &License", "AboutBox"), QDialogButtonBox::ActionRole);
	connect(pLicenseButton, SIGNAL(clicked()), this, SLOT(en_licenseDisplay()));
	QPushButton *pCloseButton = ui.buttonBox->button(QDialogButtonBox::Close);
	if (pCloseButton) pCloseButton->setDefault(true);

	ui.lblPicture->setPixmap(QPixmap(":/res/turboverse_about.png"));
	ui.lblDetails->setText(QString("<p align=\"center\"><span style=\"font-size:16pt;\">%1</span><br>"
									"%2<br>"
									"<a href=\"%3\">%4</a></p>")
							.arg(tr("Version %1", "AboutBox").arg(qApp->applicationVersion()).toHtmlEscaped())
							.arg(tr("Built %1", "AboutBox").arg(QString(__DATE__).simplified()).toHtmlEscaped())
							.arg(QString(KJVCanOpener_HOMEPAGE_URL).toHtmlEscaped())
							.arg(tr("Visit KJV Turbo Verse on GitHub", "AboutBox").toHtmlEscaped()));

	// Exactly the size of its contents:
	layout()->setSizeConstraint(QLayout::SetFixedSize);
}

CAboutDlg::~CAboutDlg()
{

}

void CAboutDlg::en_licenseDisplay()
{
	const QString strLicenseInfo =
			tr("This program is free software; you can redistribute it and/or modify it under the terms "
			"of the GNU General Public License as published by the Free Software Foundation; either "
			"version 3 of the License, or (at your option) any later version.\n\n"
			"This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; "
			"without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  "
			"See the GNU General Public License for more details.\n\n"
			"You should have received a copy of the GNU General Public License along with this program; "
			"if not, write to the Free Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.\n\n"
			"Copyright (C) 2012-2025 Donna Whisnant, a.k.a. Dewtronics.\n"
			"Contact: http://www.dewtronics.com/\n"
			"Written and Developed for Bethel Church, Festus, MO.\n\n"
			"KJV Turbo Verse is an unofficial, modified version of King James Pure Bible Search.  It has been "
			"changed since December 2026 and is not affiliated with or endorsed by the original author.\n"
			"Source code: https://github.com/mq7nota/KJVTurboVerse", "AboutBox");
	const QString strBibleText =
			tr("The King James text comes from the KJV module of the SWORD Project, by CrossWire Bible Society "
			"(http://www.crosswire.org), which grants a general public license to use it for any purpose.", "AboutBox");

	QString strLicense;
	QFile fileLicense(":/gpl-3.0.txt");
	if (fileLicense.open(QIODevice::ReadOnly)) strLicense = QString::fromUtf8(fileLicense.readAll());

	const QString strHtml = QString("<p>%1</p><p>%2</p><hr><pre>%3</pre>")
								.arg(strLicenseInfo.toHtmlEscaped().replace("\n", "<br>"))
								.arg(strBibleText.toHtmlEscaped())
								.arg(strLicense.toHtmlEscaped());

	CTextPageDlg dlg(tr("Copyright and License", "AboutBox"), strHtml, QSize(700, 520), this);
	dlg.exec();
}

// ============================================================================

CTextPageDlg::CTextPageDlg(const QString &strTitle, const QString &strHtml, const QSize &szPage, QWidget *parent)
	:	QDialog(parent, Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint)
{
	setWindowTitle(strTitle);

	QVBoxLayout *pLayout = new QVBoxLayout(this);
	QTextBrowser *pPage = new QTextBrowser(this);
	pPage->setOpenExternalLinks(true);
	pPage->document()->setDocumentMargin(10);
	pPage->setHtml(strHtml);
	pLayout->addWidget(pPage);

	QDialogButtonBox *pButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	connect(pButtons, SIGNAL(rejected()), this, SLOT(reject()));
	pButtons->button(QDialogButtonBox::Close)->setDefault(true);
	pButtons->button(QDialogButtonBox::Close)->setFocus();
	pLayout->addWidget(pButtons);

	// A page without a given height gets exactly the height of its text:
	int nHeight = szPage.height();
	if (nHeight <= 0) {
		QFont fontPage = pPage->font();
		fontPage.setPointSizeF(fontPage.pointSizeF() * 1.2);
		pPage->setFont(fontPage);
		QTextDocument docMeasure;
		docMeasure.setDefaultFont(fontPage);
		docMeasure.setDocumentMargin(pPage->document()->documentMargin());
		docMeasure.setHtml(strHtml);
		docMeasure.setTextWidth(szPage.width() - (2 * pPage->frameWidth()));
		nHeight = static_cast<int>(docMeasure.size().height()) + (2 * pPage->frameWidth()) + 8;
	}
	const QMargins margins = pLayout->contentsMargins();
	resize(szPage.width() + margins.left() + margins.right(),
			nHeight + pButtons->sizeHint().height() + qMax(pLayout->spacing(), 0) + margins.top() + margins.bottom());
}

// ============================================================================

CHelpDlg::CHelpDlg(QWidget *parent)
	:	CTextPageDlg(QObject::tr("How to Use KJV Turbo Verse", "HelpPage"), QObject::tr(
			"<h3>Searching</h3>"
			"<ul style=\"margin-left:-20px\">"
			"<li>Type a word or phrase in the <b>Search</b> box. The verses appear as you type.</li>"
			"<li><b>Add Search Phrase</b> (Ctrl+P) adds another box, for verses that have both.</li>"
			"<li><b>Scope</b> is how close together they must be: the same verse, chapter, or book.</li>"
			"<li><b>Exclude</b> leaves out verses that contain that word. <b>Disable</b> ignores the box for now. <b>Case</b> matches capital letters.</li>"
			"<li>An asterisk stands for any letters: <b>lov*</b> finds love, loved, loveth.</li>"
			"</ul>"
			"<h3>Choosing books</h3>"
			"<ul style=\"margin-left:-20px\">"
			"<li>Under <b>Search Within</b>, click the small arrows to open the list, and check the books you want.</li>"
			"</ul>"
			"<h3>Finding a passage</h3>"
			"<ul style=\"margin-left:-20px\">"
			"<li>Pick the <b>Book, Chapter, and Verse</b>, or type it in <b>Enter Passage Reference</b>: john 3:16</li>"
			"<li>Double-click a search result to read it in its chapter.</li>"
			"</ul>"
			"<h3>Copying verses</h3>"
			"<ul style=\"margin-left:-20px\">"
			"<li>Click a verse and press <b>Ctrl+C</b> to copy the whole verse with its reference. Highlight across several verses to copy them all.</li>"
			"<li>To copy only the words you highlighted, press <b>Ctrl+Shift+C</b>.</li>"
			"<li>Choose how copied verses look in <b>Settings &gt; Configure &gt; Copy Options</b>.</li>"
			"</ul>", "HelpPage"), QSize(680, 0), parent)
{

}

// ============================================================================
