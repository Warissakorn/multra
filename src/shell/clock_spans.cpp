#include "clock_spans.hpp"
#include <QRegularExpression>
#include <QStringList>
#include <cmath>

namespace multra {
namespace {
std::optional<double> secondsOf(const QString& text) {
    static const QRegularExpression form(QStringLiteral("^(\\d{1,2})[:.](\\d{2})(?:[:.](\\d{2}))?$"));
    const auto found=form.match(text.trimmed());
    if(!found.hasMatch())return {};
    const int h=found.captured(1).toInt(),m=found.captured(2).toInt(),s=found.captured(3).toInt();
    if(m>59 || s>59 || h*3600+m*60+s>86400)return {};
    return h*3600.+m*60+s;
}
}
std::optional<std::vector<ClockSpan>> clockSpans(const QString& text) {
    std::vector<ClockSpan> out;
    static const QRegularExpression apart(QStringLiteral("[,;\\n]")),to(QStringLiteral("[-\u2013]"));
    for(const auto& part:text.split(apart,Qt::SkipEmptyParts)) {
        if(part.trimmed().isEmpty())continue;
        const auto ends=part.split(to);
        if(ends.size()!=2)return {};
        const auto from=secondsOf(ends[0]),until=secondsOf(ends[1]);
        if(!from || !until || *from==*until)return {};
        if(*from<*until){out.push_back({*from,*until});continue;}
        if(*from<86400)out.push_back({*from,86400});
        if(*until>0)out.push_back({0,*until});
    }
    return out;
}
QString clockOfDay(double seconds) {
    const auto s=static_cast<int>(std::lround(seconds));
    const auto two=[](int v){return QStringLiteral("%1").arg(v,2,10,QLatin1Char('0'));};
    return two(s/3600)+":"+two(s/60%60)+(s%60?":"+two(s%60):QString());
}
QString clockSpansText(const std::vector<ClockSpan>& spans) {
    QStringList out;for(const auto& s:spans)out<<clockOfDay(s.from)+"-"+clockOfDay(s.to);
    return out.join(", ");
}
}
