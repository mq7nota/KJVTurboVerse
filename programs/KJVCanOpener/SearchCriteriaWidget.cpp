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

#include "SearchCriteriaWidget.h"

#include "PersistentSettings.h"
#include "BusyCursor.h"

#include <QColor>
#include <QAbstractItemModel>
#include <QHeaderView>
#include <QScrollBar>
#include <QTimer>

// ============================================================================

CSearchCriteriaWidget::CSearchCriteriaWidget(QWidget *parent) :
	QWidget(parent),
	m_pSearchWithinModel(nullptr),
	m_bDoingUpdate(false)
{
	ui.setupUi(this);

	ui.comboSearchScope->addItem(tr("Anywhere in Selected Search Text (Unscoped)", "ScopeMenu"), CSearchCriteria::SSME_UNSCOPED);
	ui.comboSearchScope->addItem(tr("Together in Selected Search Text", "ScopeMenu"), CSearchCriteria::SSME_WHOLE_BIBLE);
	ui.comboSearchScope->addItem(tr("Same Testament", "ScopeMenu"), CSearchCriteria::SSME_TESTAMENT);
	ui.comboSearchScope->addItem(tr("Same Book", "ScopeMenu"), CSearchCriteria::SSME_BOOK);
	ui.comboSearchScope->addItem(tr("Same Chapter", "ScopeMenu"), CSearchCriteria::SSME_CHAPTER);
	ui.comboSearchScope->addItem(tr("Same Verse", "ScopeMenu"), CSearchCriteria::SSME_VERSE);
	ui.comboSearchScope->setToolTip(tr("Select Search Scope", "MainMenu"));
	ui.comboSearchScope->setStatusTip(tr("Set Search Scope Mode for phrase searches", "MainMenu"));

	// The combo can be narrower than its entries, so keep the dropped list wide enough to read:
	ui.comboSearchScope->view()->setMinimumWidth(ui.comboSearchScope->view()->sizeHintForColumn(0) + 8);

	// Set Initial Mode:
	ui.comboSearchScope->setCurrentIndex(ui.comboSearchScope->findData(m_SearchCriteria.searchScopeMode()));

	connect(ui.comboSearchScope, SIGNAL(currentIndexChanged(int)), this, SLOT(en_changedSearchScopeMode(int)));

	connect(ui.treeViewSearchWithin, SIGNAL(doubleClicked(QModelIndex)), this, SLOT(en_SearchWithinItemActivated(QModelIndex)));

	// Setup Default TextBrightness:
	setTextBrightness(CPersistentSettings::instance()->invertTextBrightness(), CPersistentSettings::instance()->textBrightness());
	connect(CPersistentSettings::instance(), SIGNAL(changedTextBrightness(bool,int)), this, SLOT(setTextBrightness(bool,int)));
	connect(CPersistentSettings::instance(), SIGNAL(adjustDialogElementBrightnessChanged(bool)), this, SLOT(setAdjustDialogElementBrightness(bool)));
}

CSearchCriteriaWidget::~CSearchCriteriaWidget()
{

}

void CSearchCriteriaWidget::initialize(CBibleDatabasePtr pBibleDatabase)
{
	Q_ASSERT(!pBibleDatabase.isNull());
	m_pBibleDatabase = pBibleDatabase;

	begin_update();

	Q_ASSERT(m_pSearchWithinModel == nullptr);		// Must be setting for the first time
	QAbstractItemModel *pOldModel = ui.treeViewSearchWithin->model();
	m_pSearchWithinModel = new CSearchWithinModel(m_pBibleDatabase, m_SearchCriteria, this);
	ui.treeViewSearchWithin->setModel(m_pSearchWithinModel);
	// Only scroll sideways as far as the entries being shown actually go:
	ui.treeViewSearchWithin->header()->setStretchLastSection(false);
	ui.treeViewSearchWithin->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
	connect(ui.treeViewSearchWithin, SIGNAL(expanded(QModelIndex)), this, SLOT(adjustTreeViewHeight()));
	connect(ui.treeViewSearchWithin, SIGNAL(collapsed(QModelIndex)), this, SLOT(adjustTreeViewHeight()));
	if (pOldModel) delete pOldModel;

	expandTreeView();

	connect(m_pSearchWithinModel, SIGNAL(changedSearchWithin()), this, SLOT(en_changedSearchWithin()));
	connect(m_pSearchWithinModel, SIGNAL(modelReset()), this, SLOT(en_modelReset()));

	end_update();
}

void CSearchCriteriaWidget::expandTreeView()
{
	// Start with just the top-level choices showing:
	ui.treeViewSearchWithin->collapseAll();

	for (int nRow = 0; nRow < m_pSearchWithinModel->rowCount(); ++nRow) {
		ui.treeViewSearchWithin->expand(m_pSearchWithinModel->index(nRow));
	}
	adjustTreeViewHeight();
}

void CSearchCriteriaWidget::adjustTreeViewHeight()
{
	// Keep the box short, but let it grow some while the user has things expanded:
	const int MIN_ROWS = 5;
	const int MAX_ROWS = 10;

	const QTreeView *pTree = ui.treeViewSearchWithin;
	QModelIndex index = m_pSearchWithinModel->index(0);
	const int nRowHeight = pTree->sizeHintForIndex(index).height();
	int nRows = 0;
	while (index.isValid() && (nRows < MAX_ROWS)) {
		++nRows;
		index = pTree->indexBelow(index);
	}
	int nHeight = nRowHeight * qMax(nRows, MIN_ROWS) + 2 * pTree->frameWidth() + 2;
	if (pTree->header()->length() > pTree->viewport()->width()) nHeight += pTree->horizontalScrollBar()->sizeHint().height();
	if (pTree->height() != nHeight) ui.treeViewSearchWithin->setFixedHeight(nHeight);
}

void CSearchCriteriaWidget::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	if (m_pSearchWithinModel != nullptr) QTimer::singleShot(0, this, SLOT(adjustTreeViewHeight()));
}

void CSearchCriteriaWidget::en_changedSearchScopeMode(int ndx)
{
	if (m_bDoingUpdate) return;

	begin_update();

	if (ndx == -1) return;
	m_SearchCriteria.setSearchScopeMode(static_cast<CSearchCriteria::SEARCH_SCOPE_MODE_ENUM>(ui.comboSearchScope->itemData(ndx).toInt()));
	emit changedSearchCriteria();

	end_update();
}

void CSearchCriteriaWidget::en_changedSearchWithin()
{
	Q_ASSERT(m_pSearchWithinModel != nullptr);

	if (m_bDoingUpdate) return;

	begin_update();

	m_SearchCriteria.setSearchWithin(m_pSearchWithinModel->searchWithin());
	emit changedSearchCriteria();

	end_update();
}

void CSearchCriteriaWidget::en_SearchWithinItemActivated(const QModelIndex &index)
{
	if (index.isValid()) {
		CRelIndex ndxReference = m_pSearchWithinModel->data(index, CSearchWithinModel::SWMDRE_REL_INDEX_ROLE).value<CRelIndex>();
		if ((ndxReference.isSet()) &&
			(ndxReference != CSearchCriteria::SSI_COLOPHON) &&
			(ndxReference != CSearchCriteria::SSI_SUPERSCRIPTION)) {
			emit gotoIndex(CRelIndex::navigationIndexFromLogicalIndex(ndxReference));
		}
	}
}

void CSearchCriteriaWidget::en_modelReset()
{
	expandTreeView();
	emit changedSearchCriteria();
}

void CSearchCriteriaWidget::setSearchScopeMode(CSearchCriteria::SEARCH_SCOPE_MODE_ENUM mode)
{
	ui.comboSearchScope->setCurrentIndex(ui.comboSearchScope->findData(mode));
}

void CSearchCriteriaWidget::setSearchWithin(const TRelativeIndexSet &aSetSearchWithin)
{
	begin_update();

	m_SearchCriteria.setSearchWithin(aSetSearchWithin);
	m_pSearchWithinModel->setSearchWithin(m_SearchCriteria.searchWithin());
	emit changedSearchCriteria();			// This is needed because the begin/end update will prevent us from firing it in the model en_changedSearchWithin callback

	end_update();
}

void CSearchCriteriaWidget::setSearchWithin(const QString &strSearchWithin)
{
	begin_update();

	m_SearchCriteria.setSearchWithin(m_pBibleDatabase, strSearchWithin);
	m_pSearchWithinModel->setSearchWithin(m_SearchCriteria.searchWithin());
	emit changedSearchCriteria();			// This is needed because the begin/end update will prevent us from firing it in the model en_changedSearchWithin callback

	end_update();
}

void CSearchCriteriaWidget::setTextBrightness(bool bInvert, int nBrightness)
{
	QColor clrBackground = CPersistentSettings::textBackgroundColor(bInvert, nBrightness);
	QColor clrForeground = CPersistentSettings::textForegroundColor(bInvert, nBrightness);

	// Note: This will automatically cause a repaint:
//	if (CPersistentSettings::instance()->adjustDialogElementBrightness()) {
		if (!bInvert) {
			setStyleSheet(QString("QTreeView { background-color:%1; color:%2; }\n"
									"QTreeView::indicator {\n"
									"    color: %2;\n"
									"    background-color: %1;\n"
									"    width: 9px;\n"
									"    height: 9px;\n"
									"    border: 1px solid #808080;\n"
									"}\n"
									"QTreeView::indicator:checked {\n"
									"    image:url(:/res/checkbox_x_dark.png);\n"
									"}\n"
									"QTreeView::indicator:indeterminate {\n"
									"    image:url(:/res/checkbox_x_gray.png);\n"
									"}\n"
								)
								.arg(clrBackground.name())
								.arg(clrForeground.name()));
		} else {
			setStyleSheet(QString("QTreeView { background-color:%1; color:%2; }\n"
									"QTreeView::indicator {\n"
									"    color: %2;\n"
									"    background-color: %1;\n"
									"    width: 9px;\n"
									"    height: 9px;\n"
									"    border: 1px solid #808080;\n"
									"}\n"
									"QTreeView::indicator:checked {\n"
									"    image:url(:/res/checkbox_x_gray.png);\n"
									"}\n"
									"QTreeView::indicator:indeterminate {\n"
									"    image:url(:/res/checkbox_x_dark.png);\n"
									"}\n"
								)
								.arg(clrBackground.name())
								.arg(clrForeground.name()));
		}
//	} else {
//		setStyleSheet(QString("QTreeView::indicator {\n"
//								"    border: 1px solid;\n"
//								"}\n"
//								"QTreeView::indicator:checked {\n"
//								"    image:url(:/res/checkbox_x_dark.png);\n"
//								"}\n"
//								"QTreeView::indicator:indeterminate {\n"
//								"    image:url(:/res/checkbox_x_gray.png);\n"
//								"}\n"
//							  ));
//	}
}

void CSearchCriteriaWidget::setAdjustDialogElementBrightness(bool bAdjust)
{
	Q_UNUSED(bAdjust);
//	setTextBrightness(CPersistentSettings::instance()->invertTextBrightness(), CPersistentSettings::instance()->textBrightness());
}

// ============================================================================
