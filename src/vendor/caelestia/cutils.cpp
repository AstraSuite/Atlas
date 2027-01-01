// From caelestia-shell (30089ef7, plugin/src/Caelestia/cutils.cpp), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.
// Trimmed to the pure helpers; see cutils.hpp.

#include "cutils.hpp"

#include <qloggingcategory.h>
#include <qregularexpression.h>

Q_LOGGING_CATEGORY(lcCUtils, "caelestia.cutils", QtInfoMsg)

namespace caelestia::shell {

void CUtils::dependency(const QVariant& value) {
    Q_UNUSED(value);
}

bool CUtils::matchesGlob(const QString& text, const QString& pattern, bool caseSensitive) {
    const auto re = QRegularExpression::fromWildcard(pattern, caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive);
    return re.match(text).hasMatch();
}

QString CUtils::toLocalFile(const QUrl& url) {
    if (!url.isLocalFile()) {
        qCWarning(lcCUtils) << "toLocalFile: given url is not a local file" << url;
        return {};
    }

    return url.toLocalFile();
}

qreal CUtils::clamp(qreal value, qreal min, qreal max) {
    return qBound(min, value, max);
}

} // namespace caelestia::shell
