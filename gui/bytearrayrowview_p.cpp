/*
    This file is part of the Okteta Gui library, made within the KDE community.

    SPDX-FileCopyrightText: 2008-2010 Friedrich W. H. Kossebau <kossebau@kde.org>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include "bytearrayrowview_p.hpp"

// lib
#include "oktetagui.hpp"
#include "bordercolumnrenderer.hpp"
#include "bytearrayrowcolumnrenderer_p.hpp"
#include "widgetcolumnstylist.hpp"
#include "controller/dropper.hpp"
#include "cursor.hpp"
// Okteta core
#include <Okteta/ValueCodec>
// Qt
#include <QStyle>
#include <QFontDatabase>
#include <QPainter>
#include <QScrollBar>
#include <QPixmap>

namespace Okteta {

ByteArrayRowViewPrivate::ByteArrayRowViewPrivate(ByteArrayRowView* parent)
    : AbstractByteArrayViewPrivate(parent)
{
}

ByteArrayRowViewPrivate::~ByteArrayRowViewPrivate() = default;

void ByteArrayRowViewPrivate::init()
{
    Q_Q(ByteArrayRowView);

    // creating the columns in the needed order
    mByteArrayColumn =
        new ByteArrayRowColumnRenderer(mStylist, mByteArrayModel, mTableLayout, mTableRanges);

    q->addColumn(mOffsetColumn);
    q->addColumn(mOffsetBorderColumn);
    q->addColumn(mByteArrayColumn);

    // select the active column
    mActiveCoding = AbstractByteArrayView::CharCodingId;
    mInactiveCoding = AbstractByteArrayView::ValueCodingId;

    // set char encoding
    mByteArrayColumn->setValueCodec((ValueCoding)mValueCoding, mValueCodec);
    mByteArrayColumn->setCharCodec(mCharCodec);
//     mByteArrayColumn->setActiveCoding( mActiveCoding );

    adaptController();

    // do here, not in base class, as changeEvent(fontEvent) needs this init run before
    q->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
}

AbstractByteArrayView::CodingTypes ByteArrayRowViewPrivate::visibleCodings() const { return mByteArrayColumn->visibleCodings(); }
ByteArrayRowView::CodingTypeId ByteArrayRowViewPrivate::activeCoding() const { return mActiveCoding; }

void ByteArrayRowViewPrivate::setByteArrayModel(AbstractByteArrayModel* _byteArrayModel)
{
    mValueEditor->reset();

    // TODO: this fails if _byteArrayModel == null
    mByteArrayColumn->set(_byteArrayModel);

    AbstractByteArrayViewPrivate::setByteArrayModel(_byteArrayModel);
}

void ByteArrayRowViewPrivate::setBufferSpacing(PixelX ByteSpacing, int noOfGroupedBytes, PixelX GroupSpacing)
{
    if (!mByteArrayColumn->setSpacing(ByteSpacing, noOfGroupedBytes, GroupSpacing)) {
        return;
    }

    updateViewByWidth();
}

void ByteArrayRowViewPrivate::setValueCoding(AbstractByteArrayView::ValueCoding valueCoding)
{
    Q_Q(ByteArrayRowView);

    if (mValueCoding == valueCoding) {
        return;
    }

    const uint oldCodingWidth = mValueCodec->encodingWidth();

    AbstractByteArrayViewPrivate::setValueCoding(valueCoding);

    mByteArrayColumn->setValueCodec((ValueCoding)mValueCoding, mValueCodec);
    mValueEditor->adaptToValueCodecChange();

    const uint newCodingWidth = mValueCodec->encodingWidth();

    // no change in the width?
    if (newCodingWidth == oldCodingWidth) {
        q->updateColumn(*mByteArrayColumn);
    } else {
        updateViewByWidth();
    }

    emit q->valueCodingChanged(valueCoding);
}

void ByteArrayRowViewPrivate::setByteSpacingWidth(int /*PixelX*/ byteSpacingWidth)
{
    if (!mByteArrayColumn->setByteSpacingWidth(byteSpacingWidth)) {
        return;
    }
    updateViewByWidth();
}

void ByteArrayRowViewPrivate::setNoOfGroupedBytes(int noOfGroupedBytes)
{
    Q_Q(ByteArrayRowView);

    if (!mByteArrayColumn->setNoOfGroupedBytes(noOfGroupedBytes)) {
        return;
    }
    updateViewByWidth();

    emit q->noOfGroupedBytesChanged(noOfGroupedBytes);
}

void ByteArrayRowViewPrivate::setGroupSpacingWidth(int /*PixelX*/ groupSpacingWidth)
{
    if (!mByteArrayColumn->setGroupSpacingWidth(groupSpacingWidth)) {
        return;
    }
    updateViewByWidth();
}

void ByteArrayRowViewPrivate::setBinaryGapWidth(int /*PixelX*/ binaryGapWidth)
{
    if (!mByteArrayColumn->setBinaryGapWidth(binaryGapWidth)) {
        return;
    }
    updateViewByWidth();
}

void ByteArrayRowViewPrivate::setSubstituteChar(QChar substituteChar)
{
    Q_Q(ByteArrayRowView);

    if (!mByteArrayColumn->setSubstituteChar(substituteChar)) {
        return;
    }
    pauseCursor();
    q->updateColumn(*mByteArrayColumn);
    unpauseCursor();

    emit q->substituteCharChanged(substituteChar);
}

void ByteArrayRowViewPrivate::setUndefinedChar(QChar undefinedChar)
{
    Q_Q(ByteArrayRowView);

    if (!mByteArrayColumn->setUndefinedChar(undefinedChar)) {
        return;
    }
    pauseCursor();
    q->updateColumn(*mByteArrayColumn);
    unpauseCursor();

    emit q->undefinedCharChanged(undefinedChar);
}

void ByteArrayRowViewPrivate::setShowsNonprinting(bool showingNonprinting)
{
    Q_Q(ByteArrayRowView);

    if (!mByteArrayColumn->setShowingNonprinting(showingNonprinting)) {
        return;
    }
    pauseCursor();
    q->updateColumn(*mByteArrayColumn);
    unpauseCursor();

    emit q->showsNonprintingChanged(showingNonprinting);
}

void ByteArrayRowViewPrivate::setCharCoding(AbstractByteArrayView::CharCoding charCoding)
{
    Q_Q(ByteArrayRowView);

    if (mCharCoding == charCoding) {
        return;
    }

    AbstractByteArrayViewPrivate::setCharCoding(charCoding);

    pauseCursor();

    mByteArrayColumn->setCharCodec(mCharCodec);

    q->updateColumn(*mByteArrayColumn);

    unpauseCursor();

    emit q->charCodecChanged(charCodingName());
}

// TODO: join with function above!
void ByteArrayRowViewPrivate::setCharCoding(const QString& newCharCodingName)
{
    Q_Q(ByteArrayRowView);

    if (charCodingName() == newCharCodingName) {
        return;
    }

    AbstractByteArrayViewPrivate::setCharCoding(newCharCodingName);

    pauseCursor();

    mByteArrayColumn->setCharCodec(mCharCodec);

    q->updateColumn(*mByteArrayColumn);

    unpauseCursor();

    emit q->charCodecChanged(charCodingName());
}

void ByteArrayRowViewPrivate::setByteTypeColored(bool isColored)
{
    Q_Q(ByteArrayRowView);

    if (isColored == mByteArrayColumn->isByteTypeColored()) {
        return;
    }

    mByteArrayColumn->setByteTypeColored(isColored);

    pauseCursor();
    q->updateColumn(*mByteArrayColumn);
    unpauseCursor();
}

void ByteArrayRowViewPrivate::adjustTToScaledFont()
{
    Q_Q(ByteArrayRowView);

    // get new values
    const QFontMetrics newFontMetrics(renderingFont());

    mOffsetColumn->setFontMetrics(newFontMetrics);
    mByteArrayColumn->setFontMetrics(newFontMetrics);

    const int rowHeight = mByteArrayColumn->rowHeight();

    q->setLineHeight(rowHeight);

    // update all dependent structures
    mTableLayout->setNoOfLinesPerPage(q->noOfLinesPerPage());

    updateViewByWidth();
}

void ByteArrayRowViewPrivate::adjustToLayoutNoOfBytesPerLine()
{
    Q_Q(ByteArrayRowView);

    mByteArrayColumn->resetXBuffer();

    q->updateWidths();
}

QSize ByteArrayRowViewPrivate::minimumSizeHint() const
{
    Q_Q(const ByteArrayRowView);

    // TODO: better minimal width (visibility!)
    const int minWidth =
        mOffsetColumn->visibleWidth()
        + mOffsetBorderColumn->visibleWidth()
        + mByteArrayColumn->byteWidth();
    const int minHeight =
        q->lineHeight()
        + q->noOfLines() > 1 ? q->style()->pixelMetric(QStyle::PM_ScrollBarExtent) : 0;

    return {qMin(minWidth, 100), qMin(minHeight, 100)};
}

int ByteArrayRowViewPrivate::fittingBytesPerLine() const
{
    Q_Q(const ByteArrayRowView);

    const QSize newSize = q->maximumViewportSize();
    const PixelX reservedWidth =
        mOffsetColumn->visibleWidth()
        + mOffsetBorderColumn->visibleWidth();

    // abstract offset and border columns width
    const PixelX fullWidth = newSize.width() - reservedWidth;

    //  // no width left for resizeable columns? TODO: put this in resizeEvent
    //  if( fullWidth < 0 )
    //    return;

    const PixelY fullHeight = newSize.height();

    // check influence of dis-/appearing of the vertical scrollbar
    const bool verticalScrollbarIsVisible = q->verticalScrollBar()->isVisible();
    const PixelX scrollbarExtent = q->style()->pixelMetric(QStyle::PM_ScrollBarExtent);

    PixelX availableWidth = fullWidth;
    if (verticalScrollbarIsVisible) {
        availableWidth -= scrollbarExtent;
    }

    enum MatchTrial
    {
        FirstRun,
        RerunWithScrollbarOn,
        TestWithoutScrollbar
    };
    MatchTrial matchRun = FirstRun;

    // prepare needed values
    const PixelX byteWidth = mByteArrayColumn->byteWidth();
    const PixelX byteSpacingWidth = mByteArrayColumn->byteSpacingWidth();
    PixelX groupSpacingWidth;
    int noOfGroupedBytes = mByteArrayColumn->noOfGroupedBytes();
    // no grouping?
    if (noOfGroupedBytes == 0) {
        // fake no grouping by grouping with 1 and using byteSpacingWidth
        noOfGroupedBytes = 1;
        groupSpacingWidth = byteSpacingWidth;
    } else {
        groupSpacingWidth = mByteArrayColumn->groupSpacingWidth();
    }

    const PixelX byteGroupWidth =  noOfGroupedBytes * byteWidth + (noOfGroupedBytes - 1) * byteSpacingWidth;
    const PixelX totalGroupWidth = byteGroupWidth + groupSpacingWidth;

    int fittingBytesPerLine;
    int fittingBytesPerLineWithScrollbar = 0;
    for (;;) {
        //    qCDebug(LOG_OKTETA_GUI) << "matchWidth: " << fullWidth
        //              << " (v:" << visibleWidth()
        //              << ", f:" << frameWidth()
        //              << ", A:" << availableWidth
        //              << ", S:" << scrollbarExtent
        //              << ", R:" << reservedWidth << ")" << endl;

        // calculate fitting groups per line
        const int fittingGroupsPerLine = (availableWidth + groupSpacingWidth) // fake spacing after last group
                                         / totalGroupWidth;

        // calculate the fitting bytes per line by groups
        fittingBytesPerLine = noOfGroupedBytes * fittingGroupsPerLine;

        // not only full groups?
        if (mResizeStyle == AbstractByteArrayView::FullSizeLayoutStyle && noOfGroupedBytes > 1) {

            if (fittingGroupsPerLine > 0) {
                availableWidth -= fittingGroupsPerLine * totalGroupWidth; // includes additional spacing after last group

            }
//         qCDebug(LOG_OKTETA_GUI) << "Left: " << availableWidth << "("<<byteWidth<<")" ;

            if (availableWidth > 0) {
                fittingBytesPerLine += (availableWidth + byteSpacingWidth) / (byteWidth + byteSpacingWidth);
            }

            // is there not even the space for a single byte?
            if (fittingBytesPerLine == 0) {
                // ensure at least one byte per line
                fittingBytesPerLine = 1;
                // and
                break;
            }
        }
        // is there not the space for a single group?
        else if (fittingBytesPerLine == 0) {
            // ensures at least one group
            fittingBytesPerLine = noOfGroupedBytes;
            break;
        }

//    qCDebug(LOG_OKTETA_GUI) << "meantime: " << fittingGroupsPerLine << " (T:" << totalGroupWidth
//              << ", h:" << byteGroupWidth
//              << ", s:" << groupSpacingWidth << ") " <<fittingBytesPerLine<< endl;

        const int newNoOfLines = (mTableLayout->length() + mTableLayout->startOffset() + fittingBytesPerLine - 1)
                                 / fittingBytesPerLine;
        const PixelY newHeight =  newNoOfLines * q->lineHeight();

        if (verticalScrollbarIsVisible) {
            if (matchRun == TestWithoutScrollbar) {
                // did the test without the scrollbar fail, don't the data fit into the view?
                if (newHeight > fullHeight) {
                    // reset to old calculated value
                    fittingBytesPerLine =  fittingBytesPerLineWithScrollbar;
                }
                break;
            }

            // a chance for to perhaps fit in height?
            if (fittingBytesPerLine <= mTableLayout->noOfBytesPerLine()) {
                // remember this trial's result and calc number of bytes with vertical scrollbar on
                fittingBytesPerLineWithScrollbar = fittingBytesPerLine;
                availableWidth = fullWidth;
                matchRun = TestWithoutScrollbar;
                //          qCDebug(LOG_OKTETA_GUI) << "tested without scrollbar..." ;
                continue;
            }
        } else {
            // doesn't it fit into the height anymore?
            if (newHeight > fullHeight && matchRun == FirstRun) {
                // need for a scrollbar has risen... ->less width, new calculation
                availableWidth = fullWidth - scrollbarExtent;
                matchRun = RerunWithScrollbarOn;
                //          qCDebug(LOG_OKTETA_GUI) << "rerun with scrollbar on..." ;
                continue;
            }
        }

        break;
    }

    return fittingBytesPerLine;
}

void ByteArrayRowViewPrivate::setVisibleCodings(int newCodings)
{
    Q_Q(ByteArrayRowView);

    const int oldCodings = visibleCodings();

    // no changes or no column selected?
    if (newCodings == oldCodings || !(newCodings & AbstractByteArrayView::ValueAndCharCodings)) {
        return;
    }

    mByteArrayColumn->setVisibleCodings(newCodings);

    // active coding not visible anymore?
    const bool isActiveStillVisible = (mActiveCoding & newCodings);
    if (!isActiveStillVisible) {
        mActiveCoding = static_cast<AbstractByteArrayView::CodingTypeId>(newCodings);
        mInactiveCoding = AbstractByteArrayView::NoCodingId;
        adaptController();
    } else {
        mInactiveCoding = static_cast<AbstractByteArrayView::CodingTypeId>(newCodings ^ mActiveCoding);
    }

    const int rowHeight = mByteArrayColumn->rowHeight();
    q->setLineHeight(rowHeight);

    updateViewByWidth();

    emit q->visibleByteArrayCodingsChanged(newCodings);
}

void ByteArrayRowViewPrivate::setActiveCoding(AbstractByteArrayView::CodingTypeId codingId)
{
    // no changes or not visible?
    if (codingId == mActiveCoding) {
        return;
    }

    pauseCursor();
    mValueEditor->finishEdit();

    mActiveCoding = codingId;
    // TODO: rework enum juggling with CodingTypeId & CodingTypes
    mInactiveCoding = static_cast<AbstractByteArrayView::CodingTypeId>(visibleCodings() ^ static_cast<AbstractByteArrayView::CodingTypes>(codingId));

    adaptController();

    ensureCursorVisible();
    unpauseCursor();
}

void ByteArrayRowViewPrivate::placeCursor(QPoint point)
{
    Q_Q(ByteArrayRowView);

    const int lineIndex = q->lineAt(point.y());
    const PixelY lineY = lineIndex * q->lineHeight();
    const PixelY y = point.y() - lineY;

    const AbstractByteArrayView::CodingTypeId codingId = mByteArrayColumn->codingIdofY(y);

    // switch active column if needed
    if (codingId != mActiveCoding) {
        mActiveCoding = codingId;
        mInactiveCoding = (codingId != AbstractByteArrayView::ValueCodingId) ? AbstractByteArrayView::ValueCodingId :
                          AbstractByteArrayView::CharCodingId;
    }

    adaptController();

    // get coord of click and whether this click was closer to the end of the pos
    const int linePosition = mByteArrayColumn->magneticLinePositionOfX(point.x());
    const Coord coord(linePosition, lineIndex);

    mTableCursor->gotoCCoord(coord);
    emit q->cursorPositionChanged(cursorPosition());
}

Address ByteArrayRowViewPrivate::indexByPoint(QPoint point) const
{
    Q_Q(const ByteArrayRowView);

    const int lineIndex = q->lineAt(point.y());
    const int linePosition = mByteArrayColumn->linePositionOfX(point.x());

    const Coord coord(linePosition, lineIndex);

    return mTableLayout->indexAtCCoord(coord);
}

AbstractByteArrayView::CodingTypeId ByteArrayRowViewPrivate::codingByPoint(QPoint point) const
{
    Q_Q(const ByteArrayRowView);

    const int lineIndex = q->lineAt(point.y());
    const PixelY lineY = lineIndex * q->lineHeight();
    const PixelY y = point.y() - lineY;

    const AbstractByteArrayView::CodingTypeId result = mByteArrayColumn->codingIdofY(y);
    return result;
}

QPoint ByteArrayRowViewPrivate::dragTopLeft(Coord coord, AbstractByteArrayView::CodingTypeId codingId) const
{
    Q_UNUSED(codingId)
    return mByteArrayColumn->d_func()->byteTopLeft(coord);
}

void ByteArrayRowViewPrivate::blinkCursor()
{
    // skip the cursor drawing?
    if (mCursorPaused || mValueEditor->isInEditMode()) {
        return;
    }

    // switch the cursor state
    mBlinkCursorVisible = !mBlinkCursorVisible;
    updateCursor(*mByteArrayColumn, mActiveCoding);
}

void ByteArrayRowViewPrivate::updateCursors()
{
    createCursorPixmaps();

    mBlinkCursorVisible = true;
    updateCursor(*mByteArrayColumn, mActiveCoding);
    updateCursor(*mByteArrayColumn, mInactiveCoding);
}

void ByteArrayRowViewPrivate::pauseCursor()
{
    mCursorPaused = true;

    mBlinkCursorVisible = false;
    updateCursor(*mByteArrayColumn, mActiveCoding);
    updateCursor(*mByteArrayColumn, mInactiveCoding);
}

QRect ByteArrayRowViewPrivate::cursorRect() const
{
    Q_Q(const ByteArrayRowView);

    QRect cursorRect = mByteArrayColumn->byteRect(mTableCursor->coord(), mActiveCoding);
    cursorRect.translate(-q->xOffset(), -q->yOffset());

    return cursorRect;
}

// TODO: should be movable to base class
void ByteArrayRowViewPrivate::updateCursor(const ByteArrayRowColumnRenderer& column, AbstractByteArrayView::CodingTypeId codingId)
{
    Q_Q(ByteArrayRowView);

    const bool isCodingVisible = (column.visibleCodings() & static_cast<AbstractByteArrayView::CodingTypes>(codingId));
    if (!isCodingVisible) {
        return;
    }

    QRect cursorRect = column.byteRect(mTableCursor->coord(), codingId);
    cursorRect.translate(-q->xOffset(), -q->yOffset());

    q->viewport()->update(cursorRect);
}

void ByteArrayRowViewPrivate::createCursorPixmaps()
{
    Q_Q(ByteArrayRowView);

    const PixelX byteWidth = mByteArrayColumn->byteWidth();

    // create mCursorPixmaps
    mCursorPixmaps->setSize(byteWidth, mByteArrayColumn->digitHeight(), q->devicePixelRatio());

    const Address index = mTableCursor->validIndex();

    QPainter painter;
    painter.begin(&mCursorPixmaps->offPixmap());
    initPainterFromWidget(&painter);
    mByteArrayColumn->renderByte(&painter, index, mActiveCoding);
    painter.end();

    painter.begin(&mCursorPixmaps->onPixmap());
    initPainterFromWidget(&painter);
    mByteArrayColumn->renderCursor(&painter, index, mActiveCoding);
    painter.end();

    // calculate the shape
    PixelX cursorX;
    PixelX cursorW;
    const int insertCursorWidth = q->style()->pixelMetric(QStyle::PM_TextCursorWidth);
    if (isCursorBehind()) {
        cursorX = qMax(0, byteWidth - insertCursorWidth);
        cursorW = insertCursorWidth;
    } else {
        cursorX = 0;
        cursorW = mOverWrite ? -1 : insertCursorWidth;
    }
    mCursorPixmaps->setShape(cursorX, cursorW, q->devicePixelRatio());
}

void ByteArrayRowViewPrivate::drawActiveCursor(QPainter* painter)
{
    Q_Q(ByteArrayRowView);

    // any reason to skip the cursor drawing?
    if (!q->hasFocus() && !q->viewport()->hasFocus() && !mDropper->isActive()) {
        return;
    }

    const int x = mByteArrayColumn->xOfLinePosition(mTableCursor->pos());
    const int y = q->lineHeight() * mTableCursor->line()
                  + mByteArrayColumn->yOfCodingId(mActiveCoding);

    painter->translate(x, y);

    // paint edited byte?
    if (mValueEditor->isInEditMode()) {
        const Address index = mTableCursor->index();

        if (mBlinkCursorVisible) {
            mByteArrayColumn->renderEditedByte(painter, mValueEditor->value(), mValueEditor->valueAsString());
        } else {
            mByteArrayColumn->renderByte(painter, index, mActiveCoding);
        }
    } else {
        painter->drawPixmap(mCursorPixmaps->cursorX(), 0,
                            mBlinkCursorVisible ? mCursorPixmaps->onPixmap() : mCursorPixmaps->offPixmap(),
                            mCursorPixmaps->shapeX(), 0, mCursorPixmaps->shapeW(), -1);
    }

    painter->translate(-x, -y);
}

void ByteArrayRowViewPrivate::drawInactiveCursor(QPainter* painter)
{
    Q_Q(ByteArrayRowView);

    // any reason to skip the cursor drawing?
    if (mInactiveCoding == AbstractByteArrayView::NoCodingId
        || mCursorPaused
        || (!mCursorPaused && !q->hasFocus() && !q->viewport()->hasFocus() && !mDropper->isActive())) {
        return;
    }

    const Address index = mTableCursor->validIndex();

    const int x = mByteArrayColumn->xOfLinePosition(mTableCursor->pos());
    const int y = q->lineHeight() * mTableCursor->line()
                  + mByteArrayColumn->yOfCodingId(mInactiveCoding);
    painter->translate(x, y);

    const ByteArrayRowColumnRenderer::FrameStyle frameStyle =
        mTableCursor->isBehind() ?                   ByteArrayRowColumnRenderer::Right :
        (mOverWrite || mValueEditor->isInEditMode()) ? ByteArrayRowColumnRenderer::Frame :
        ByteArrayRowColumnRenderer::Left;
    mByteArrayColumn->renderFramedByte(painter, index, mInactiveCoding, frameStyle);

    painter->translate(-x, -y);
}

void ByteArrayRowViewPrivate::renderColumns(QPainter* painter, int cx, int cy, int cw, int ch)
{
    Q_Q(ByteArrayRowView);

    // TODO: consider moving font zooming into ColumnsView
    painter->setFont(renderingFont());

    q->AbstractByteArrayView::renderColumns(painter, cx, cy, cw, ch);
    // TODO: update non blinking cursors. Should this perhaps be done in the buffercolumn?
    // Then it needs to know about inactive, insideByte and the like... well...
    // perhaps subclassing the buffer columns even more, to CharByteArrayColumnRenderer and ValueByteArrayColumnRenderer?

    if (q->visibleLines(PixelYRange::fromWidth(cy, ch)).includes(mTableCursor->line())) {
        drawActiveCursor(painter);
        drawInactiveCursor(painter);
    }
}

void ByteArrayRowViewPrivate::updateChanged()
{
    Q_Q(ByteArrayRowView);

    const int xOffset = q->xOffset();
    const PixelXRange Xs = PixelXRange::fromWidth(xOffset, q->visibleWidth());

    // do updates in offset column
    const LineRange changedOffsetLines = mTableRanges->changedOffsetLines();
    if (!changedOffsetLines.isEmpty()) {
        q->updateColumn(*mOffsetColumn, changedOffsetLines);
    }

    // collect affected buffer columns
    QVector<ByteArrayRowColumnRenderer*> dirtyColumns;

    if (mByteArrayColumn->overlaps(Xs)) {
        dirtyColumns.append(mByteArrayColumn);
        mByteArrayColumn->prepareRendering(Xs);
    }

    // any columns to paint?
    if (!dirtyColumns.isEmpty()) {
        // calculate affected lines/indizes
        const LinePositionRange fullPositions(0, mTableLayout->noOfBytesPerLine() - 1);
        CoordRange visibleRange(fullPositions, q->visibleLines());

        const int lineHeight = q->lineHeight();
        CoordRange changedRange;
        // as there might be multiple selections on this line redo until no more is changed
        while (getNextChangedRange(&changedRange, visibleRange)) {
            PixelY cy = q->yOffsetOfLine(changedRange.start().line());

            // only one line?
            if (changedRange.start().line() == changedRange.end().line()) {
                const LinePositionRange changedPositions(changedRange.start().pos(), changedRange.end().pos());
                for (auto column : qAsConst(dirtyColumns)) {
                    const PixelXRange xPixels = column->xsOfLinePositionsInclSpaces(changedPositions);

                    q->viewport()->update(xPixels.start() - xOffset, cy, xPixels.width(), lineHeight);
                }
            }
            //
            else {
                // first line
                const LinePositionRange firstChangedPositions(changedRange.start().pos(), fullPositions.end());
                for (auto column : qAsConst(dirtyColumns)) {
                    const PixelXRange XPixels = column->xsOfLinePositionsInclSpaces(firstChangedPositions);

                    q->viewport()->update(XPixels.start() - xOffset, cy, XPixels.width(), lineHeight);
                }

                // at least one full line?
                for (int l = changedRange.start().line() + 1; l < changedRange.end().line(); ++l) {
                    cy += lineHeight;
                    for (auto column : qAsConst(dirtyColumns)) {
                        const PixelXRange XPixels = column->xsOfLinePositionsInclSpaces(fullPositions);

                        q->viewport()->update(XPixels.start() - xOffset, cy, XPixels.width(), lineHeight);
                    }
                }

                // last line
                cy += lineHeight;
                const LinePositionRange lastChangedPositions(fullPositions.start(), changedRange.end().pos());
                for (auto column : qAsConst(dirtyColumns)) {
                    const PixelXRange XPixels = column->xsOfLinePositionsInclSpaces(lastChangedPositions);

                    q->viewport()->update(XPixels.start() - xOffset, cy, XPixels.width(), lineHeight);
                }
            }

            // continue the search at the overnext index
            visibleRange.setStart(changedRange.end() + 1); // +2 ); TODO: currently bounding ranges are not merged
            if (!visibleRange.isValid()) {
                break;
            }
        }
    }

    mTableRanges->resetChangedRanges();
}

void ByteArrayRowViewPrivate::ensureCursorVisible()
{
    ensureVisible(*mByteArrayColumn, mTableCursor->coord());
}

void ByteArrayRowViewPrivate::ensureVisible(const AddressRange& range, bool ensureStartVisible)
{
    const CoordRange coords = mTableLayout->coordRangeOfIndizes(range);

    // TODO: this is a make-it-work-hack, better do a smart calculation
    ensureVisible(*mByteArrayColumn, ensureStartVisible ? coords.end() : coords.start());
    ensureVisible(*mByteArrayColumn, ensureStartVisible ? coords.start() : coords.end());
}

void ByteArrayRowViewPrivate::ensureVisible(const ByteArrayRowColumnRenderer& column, Coord coord)
{
    Q_Q(ByteArrayRowView);

    if (!coord.isValid()) {
        return;
    }

    const QRect byteRect = column.byteRect(coord);

    const PixelXRange byteXs = PixelXRange::fromWidth(byteRect.x(), byteRect.width());
    const PixelYRange byteYs = PixelYRange::fromWidth(byteRect.y(), byteRect.height());

    const PixelXRange visibleXs = PixelXRange::fromWidth(q->xOffset(), q->visibleWidth());
    const PixelYRange visibleYs = PixelXRange::fromWidth(q->yOffset(), q->visibleHeight());

    q->horizontalScrollBar()->setValue(visibleXs.startForInclude(byteXs));
    q->verticalScrollBar()->setValue(visibleYs.startForInclude(byteYs));
}

QPixmap ByteArrayRowViewPrivate::bytesAsPixmap(const CoordRange& coordRange,
                                               AbstractByteArrayView::CodingTypeId codingId, qreal dpr) const
{
    Q_Q(const ByteArrayRowView);

    if (!coordRange.isValid()) {
        return {};
    }

    // using some internal API for now
    ByteArrayRowColumnRendererPrivate* const byteArrayColumnPrivate = mByteArrayColumn->d_func();

    // calculate the height / width / scale
    const int lines = coordRange.lines();
    int x;
    int w;
    const Okteta::PixelY lineHeight = q->lineHeight();
    if (lines == 1) {
        const LinePositionRange positions(coordRange.start().pos(), coordRange.end().pos());
        const PixelXRange xRange = byteArrayColumnPrivate->columnXsOfLinePositions(LinePositionRange(positions));
        x = xRange.start();
        w = xRange.width();
    } else {
        x = 0;
        w = mByteArrayColumn->width();
    }
    int h = lines * lineHeight;

    // Create a pixmap this selection and set it, if not null
    QPixmap pixmap(w * dpr, h * dpr);
    if (pixmap.isNull()) {
        return pixmap;
    }
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter;
    painter.begin(&pixmap);
    initPainterFromWidget(&painter);
    Okteta::Line renderLine = coordRange.start().line();
    if (lines == 1) {
        painter.translate(-x, 0);
        const LinePositionRange positions(coordRange.start().pos(), coordRange.end().pos());
        byteArrayColumnPrivate->renderPlainTextLinePositions(&painter, renderLine, positions, codingId);
    } else {
        const LinePosition lastPos = mTableLayout->noOfBytesPerLine() - 1;
        const LinePositionRange firstLinePositions(coordRange.start().pos(), lastPos);
        byteArrayColumnPrivate->renderPlainTextLinePositions(&painter, renderLine++, firstLinePositions, codingId);
        const LinePositionRange middleLinePositions(0, lastPos);
        for (int i = 2; i < lines; ++i) {
            painter.translate(0, lineHeight);
            byteArrayColumnPrivate->renderPlainTextLinePositions(&painter, renderLine++, middleLinePositions, codingId);
        }
        painter.translate(0, lineHeight);
        const LinePositionRange lastLinePositions(0, coordRange.end().pos());
        byteArrayColumnPrivate->renderPlainTextLinePositions(&painter, renderLine, lastLinePositions, codingId);
    }

    painter.end();

    return pixmap;
}

}
