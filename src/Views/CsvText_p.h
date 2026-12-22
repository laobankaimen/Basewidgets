#pragma once
#include <QString>
namespace basewidgets {
inline QString escapeCsvField(const QString& v, const QString& delim)
{
    const bool needsQuote = v.contains('"') || v.contains('\n') || v.contains('\r') || (!delim.isEmpty() && v.contains(delim));
    if (!needsQuote) return v;
    QString out = v;
    out.replace('"', "\"\"");
    return QString("\"%1\"").arg(out);
}

}
