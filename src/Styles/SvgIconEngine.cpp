/*******************************************************************************
** Qt Advanced Stylesheets
** Copyright (C) 2022 Uwe Kindler
**
** This library is free software; you can redistribute it and/or
** modify it under the terms of the GNU Lesser General Public
** License as published by the Free Software Foundation; either
** version 2.1 of the License, or (at your option) any later version.
**
** This library is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
** Lesser General Public License for more details.
**
** You should have received a copy of the GNU Lesser General Public
** License along with this library; If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/


//============================================================================
/// \file   AdvancedStylesheet.cpp
/// \author Uwe Kindler
/// \date   13.12.2021
/// \brief  Implementation of CAdvancedStylesheet class
//============================================================================

//============================================================================
//                                   INCLUDES
//============================================================================
#include <basewidgets/Styles/QtAdvancedStylesheet.h>
#include <basewidgets/Styles/acss_globals.h>
#include <iostream>

#include <QMap>
#include <QXmlStreamReader>
#include <QFile>
#include <QDebug>
#include <QDir>
#include <QPointer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QIcon>
#include <QApplication>
#include <QPalette>
#include <QStyle>
#include <QIconEngine>
#include <QSvgRenderer>
#include <QPainter>
#include <QSet>
#include <QMutex>
#include <QMutexLocker>
#include <QDateTime>


#include "SvgIconEngine_p.h"
namespace acss {
class CSVGIconEngine;
Q_GLOBAL_STATIC(QSet<CSVGIconEngine*>, IconEngineInstances)
Q_GLOBAL_STATIC(QMutex, IconEngineInstancesMutex)

/**
 * SvgIcon engine that supports loading from memory buffer
 */
class CSVGIconEngine : public QIconEngine
{
private:
	QByteArray m_SvgTemplate;
	QByteArray m_SvgContent; ///< memory buffer with SVG data load from file
	QPointer<QtAdvancedStylesheet> m_AdvancedStyleheet;

public:
	/**
	 * Creates an icon engine with the given SVG content an assigned
	 * AndvancedStylesheet object
	 */
	explicit CSVGIconEngine(const QByteArray &SvgContent, QtAdvancedStylesheet* Styleeheet)
		: m_SvgTemplate(SvgContent),
		  m_AdvancedStyleheet(Styleeheet)
	{
		update();
		QMutexLocker Locker(IconEngineInstancesMutex());
		IconEngineInstances->insert(this);
	}

	/**
	 * Removes itself from the set of instances
	 */
	virtual ~CSVGIconEngine()
	{
		if (!IconEngineInstances.isDestroyed())
		{
			QMutexLocker Locker(IconEngineInstancesMutex());
			IconEngineInstances->remove(this);
		}
	}

	/**
	 * Update the SVG content with the current theme icon colors
	 */
	void update()
	{
		m_SvgContent = m_SvgTemplate;
		if (m_AdvancedStyleheet) m_AdvancedStyleheet->replaceSvgColors(m_SvgContent);
	}

	/**
	 * Calls update for all Icon engine instances
	 */
	static void updateAllIcons()
	{
		if (IconEngineInstances.isDestroyed())
		{
			return;
		}

		QMutexLocker Locker(IconEngineInstancesMutex());
		for (auto Engine : *IconEngineInstances)
		{
			Engine->update();
		}
	}

	virtual void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode,
	    QIcon::State state) override
	{
		Q_UNUSED(state);
		QSvgRenderer renderer(m_SvgContent);
		if (!renderer.isValid() || rect.isEmpty()) return;
		const QSizeF intrinsic = renderer.viewBoxF().size();
		const QSizeF fitted = intrinsic.isEmpty() ? QSizeF(rect.size()) : intrinsic.scaled(rect.size(), Qt::KeepAspectRatio);
		const QRectF target(QPointF(rect.x()+(rect.width()-fitted.width())/2., rect.y()+(rect.height()-fitted.height())/2.), fitted);
		painter->save();
		if (mode == QIcon::Disabled) painter->setOpacity(painter->opacity()*.45);
		renderer.render(painter, target);
		painter->restore();
	}

	virtual QIconEngine* clone() const override
	{
		return new CSVGIconEngine(m_SvgTemplate, m_AdvancedStyleheet);
	}

	virtual QPixmap pixmap(const QSize &size, QIcon::Mode mode,
	    QIcon::State state) override
	{
		// This function is necessary to create an EMPTY pixmap. It's called always
		// before paint()
		QImage img(size, QImage::Format_ARGB32);
		img.fill(qRgba(0, 0, 0, 0));
		QPixmap pix = QPixmap::fromImage(img, Qt::NoFormatConversion);
		{
			QPainter painter(&pix);
			QRect r(QPoint(0.0, 0.0), size);
			this->paint(&painter, r, mode, state);
		}
		return pix;
	}
};


QIcon createSvgIcon(const QByteArray& data, QtAdvancedStylesheet* manager) { return QIcon(new CSVGIconEngine(data,manager)); }
void updateSvgIcons() { CSVGIconEngine::updateAllIcons(); }
}
