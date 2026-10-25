#include "studio/samples.hpp"

namespace studio {
namespace {
    using shared_ui::qt::readout_freshness;
    using shared_ui::qt::readout_item;
    using shared_ui::qt::readout_tone;

    struct sample_row {
        const char* brief;
        const char* long_form;
        const char* german;
        const char* value;
        const char* unit;
        const char* detail;
        readout_tone tone;
    };

    // Kcuckoounter's Classic status text "Status: Running  Score: 14/16
    // Time: 00:04:12" and "Pickup interval: 300 ms", as the Instrument strip
    // (D-HUD-1) paints them; the clock is gold.
    constexpr sample_row session_rows[] {
        { "Status", "Session status", "Status", "Running", "", "",
          readout_tone::normal },
        { "Score", "Correct answers / questions", "Richtige / Fragen", "14/16",
          "", "", readout_tone::normal },
        { "Pickup", "Pickup interval", "Aufnahmeintervall", "300", "ms", "",
          readout_tone::normal },
        { "Time", "Elapsed session time", "Verstrichene Zeit", "00:04:12", "",
          "", readout_tone::accent },
    };

    // Yodau's GUI-delivery observations in short form: arrival rates are
    // EMAs of GUI arrivals, not decoder or detector rates; the analysis
    // figure is a policy target, not a measurement.
    constexpr sample_row stream_rows[] {
        { "Input", "Input delivery (GUI arrival)", "Eingang (GUI-Ankunft)",
          "24.0", "fps", "arrival EMA · 1.2 s ago", readout_tone::normal },
        { "Result", "Processed-result delivery", "Ergebniszustellung", "8.1",
          "fps", "arrival EMA · 0.4 s ago", readout_tone::normal },
        { "Result size", "Last processed-result size", "Ergebnisgröße",
          "640×360", "px", "last callback", readout_tone::normal },
        { "Analysis target", "Analysis target, not measured",
          "Analyseziel (nicht gemessen)", "8", "fps", "automatic policy",
          readout_tone::normal },
    };

    // The same four rows as Yodau's inspector writes them.
    constexpr const char* stream_inspector[] {
        "Recent — 1.2 s since GUI delivery\n24.0 fps (arrival EMA)\n"
        "1920 × 1080 px",
        "Recent — 0.4 s since GUI delivery\n8.1 fps (arrival EMA)\n"
        "640 × 360 px",
        "line_crossing | bg mog2 focus moving",
        "Automatic policy\nRepaint target: 24 fps\nAnalysis target: 8 fps\n"
        "Processing pixel target: 230400 px",
    };
    constexpr const char* stream_inspector_labels[][3] {
        { "Input delivery", "Input delivery (GUI arrival)",
          "Eingangszustellung" },
        { "Processed-result delivery", "Processed-result delivery",
          "Ergebniszustellung" },
        { "Last reported summary", "Last reported summary (may predate edits)",
          "Letzte Zusammenfassung" },
        { "Targets, not measured throughput",
          "Targets, not measured throughput",
          "Ziele, kein gemessener Durchsatz" },
    };
} // namespace

QList<readout_item> sample_items(
    const sample_set set, const label_length length,
    const sample_condition condition, const bool inspector
) {
    const bool session = set == sample_set::session;
    const auto& rows = session ? session_rows : stream_rows;
    QList<readout_item> items;
    for (qsizetype i = 0; i < 4; ++i) {
        const sample_row& row = rows[i];
        readout_item item;
        const int form = length == label_length::long_form ? 1
            : length == label_length::german               ? 2
                                                           : 0;
        if (!session && inspector) {
            item.label = QString::fromUtf8(stream_inspector_labels[i][form]);
            item.value = QString::fromUtf8(stream_inspector[i]);
        } else {
            item.label = QString::fromUtf8(
                form == 1       ? row.long_form
                    : form == 2 ? row.german
                                : row.brief
            );
            item.value = QString::fromUtf8(row.value);
            item.unit = QString::fromUtf8(row.unit);
            item.detail = QString::fromUtf8(row.detail);
        }
        item.tone = row.tone;
        items.append(item);
    }
    if (condition == sample_condition::missing) {
        // Kcuckoounter shows only the status before a scored session;
        // Yodau reports no sample before the first processed callback.
        readout_item& item = items[1];
        item.available = false;
        item.value.clear();
        item.unit.clear();
        item.detail = session ? QStringLiteral("No scored session")
                              : QStringLiteral("No sample");
    } else if (condition == sample_condition::stale && !session) {
        // One delivery path ages alone; input keeps arriving.
        readout_item& result = items[1];
        result.freshness = readout_freshness::stale;
        if (inspector)
            result.value = QStringLiteral(
                "Stale — 3.4 s since GUI delivery\n8.1 fps (arrival EMA)\n"
                "640 × 360 px"
            );
        else
            result.detail = QStringLiteral("arrival EMA · 3.4 s ago");
        items[0].freshness = readout_freshness::live;
    }
    return items;
}

QString sample_name(const sample_set set) {
    return set == sample_set::session ? QStringLiteral("Session HUD")
                                      : QStringLiteral("GUI observations");
}
} // namespace studio
