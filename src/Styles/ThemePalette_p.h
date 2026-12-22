#pragma once
#include <QMap>
#include <QPalette>
namespace acss {
/**
 * Groups the data the build a parsed palette color entry
 */
struct PaletteColorEntry
{
	QPalette::ColorGroup Group;
	QPalette::ColorRole Role;
	QString ColorVariable;

	PaletteColorEntry(QPalette::ColorGroup group = QPalette::Active,
		QPalette::ColorRole role = QPalette::NoRole,
		const QString& variable = QString())
		: Group(group), Role(role), ColorVariable(variable) {}

	bool isValid() const
	{
		return !ColorVariable.isEmpty() && Role != QPalette::NoRole;
	}
};

/**
 * Converts a color role string into a color role enum
 */
static QPalette::ColorRole colorRoleFromString(const QString& Text)
{
	static QMap<QString, QPalette::ColorRole> ColorRoleMap =
		{{"WindowText", QPalette::WindowText},
		 {"Button", QPalette::Button},
		 {"Light", QPalette::Light},
		 {"Midlight", QPalette::Midlight},
		 {"Dark", QPalette::Dark},
		 {"Mid", QPalette::Mid},
		 {"Text", QPalette::Text},
		 {"BrightText", QPalette::BrightText},
		 {"ButtonTextd", QPalette::ButtonText},
		 {"Base", QPalette::Base},
		 {"Window", QPalette::Window},
		 {"Shadow", QPalette::Shadow},
		 {"Highlight", QPalette::Highlight},
		 {"HighlightedText", QPalette::HighlightedText},
		 {"Link", QPalette::Link},
		 {"LinkVisited", QPalette::LinkVisited},
		 {"AlternateBase", QPalette::AlternateBase},
         {"NoRole", QPalette::NoRole},
         {"ToolTipBase", QPalette::ToolTipBase},
         {"ToolTipText", QPalette::ToolTipText},
#if QT_VERSION >= 0x050C00
         {"PlaceholderText", QPalette::PlaceholderText}
#endif
	};

	return ColorRoleMap.value(Text, QPalette::NoRole);
}


template <class Key, class T>
static void insertIntoMap(QMap<Key, T>& Map, const QMap<Key, T> &map)
{
#if QT_VERSION >= 0x050F00
    Map.insert(map);
#else
    for (auto itc = map.constBegin(); itc != map.constEnd(); ++itc)
    {
        Map.insert(itc.key(), itc.value());
    }
#endif
}


/**
 * Returns the color group string for a given QPalette::ColorGroup
 */
static QString colorGroupString(QPalette::ColorGroup ColorGroup)
{
	switch (ColorGroup)
	{
	case QPalette::Active: return "active";
	case QPalette::Disabled: return "disabled";
	case QPalette::Inactive: return "inactive";
	default:
		return QString();
	}

	return QString();
}


}
