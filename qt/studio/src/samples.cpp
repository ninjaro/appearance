#include "studio/samples.hpp"
#include "studio/widgets.hpp"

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
    // paints them, with a gold clock.
    constexpr sample_row session_rows[] {
        { QT_TRANSLATE_NOOP("studio_text", "Status"),
          QT_TRANSLATE_NOOP("studio_text", "Session status"), "Status",
          QT_TRANSLATE_NOOP("studio_text", "Running"), "", "",
          readout_tone::normal },
        { QT_TRANSLATE_NOOP("studio_text", "Score"),
          QT_TRANSLATE_NOOP("studio_text", "Correct answers / questions"),
          "Richtige / Fragen", "14/16", "", "", readout_tone::normal },
        { QT_TRANSLATE_NOOP("studio_text", "Pickup"),
          QT_TRANSLATE_NOOP("studio_text", "Pickup interval"),
          "Aufnahmeintervall", "300", QT_TRANSLATE_NOOP("studio_text", "ms"),
          "", readout_tone::normal },
        { QT_TRANSLATE_NOOP("studio_text", "Time"),
          QT_TRANSLATE_NOOP("studio_text", "Elapsed session time"),
          "Verstrichene Zeit", "00:04:12", "", "", readout_tone::accent },
    };

    // Yodau's GUI-delivery observations in short form: arrival rates are
    // EMAs of GUI arrivals, not decoder or detector rates; the analysis
    // figure is a policy target, not a measurement.
    constexpr sample_row stream_rows[] {
        { QT_TRANSLATE_NOOP("studio_text", "Input"),
          QT_TRANSLATE_NOOP("studio_text", "Input delivery (GUI arrival)"),
          "Eingang (GUI-Ankunft)", "24.0",
          QT_TRANSLATE_NOOP("studio_text", "fps"),
          QT_TRANSLATE_NOOP("studio_text", "arrival EMA · 1.2 s ago"),
          readout_tone::normal },
        { QT_TRANSLATE_NOOP("studio_text", "Result"),
          QT_TRANSLATE_NOOP("studio_text", "Processed-result delivery"),
          "Ergebniszustellung", "8.1", QT_TRANSLATE_NOOP("studio_text", "fps"),
          QT_TRANSLATE_NOOP("studio_text", "arrival EMA · 0.4 s ago"),
          readout_tone::normal },
        { QT_TRANSLATE_NOOP("studio_text", "Result size"),
          QT_TRANSLATE_NOOP("studio_text", "Last processed-result size"),
          "Ergebnisgröße", "640×360", QT_TRANSLATE_NOOP("studio_text", "px"),
          QT_TRANSLATE_NOOP("studio_text", "last callback"),
          readout_tone::normal },
        { QT_TRANSLATE_NOOP("studio_text", "Analysis target"),
          QT_TRANSLATE_NOOP("studio_text", "Analysis target, not measured"),
          "Analyseziel (nicht gemessen)", "8",
          QT_TRANSLATE_NOOP("studio_text", "fps"),
          QT_TRANSLATE_NOOP("studio_text", "automatic policy"),
          readout_tone::normal },
    };

    // The same four rows as Yodau's inspector writes them.
    constexpr const char* stream_inspector[] {
        QT_TRANSLATE_NOOP(
            "studio_text",
            "Recent — 1.2 s since GUI delivery\n24.0 fps (arrival EMA)\n"
            "1920 × 1080 px"
        ),
        QT_TRANSLATE_NOOP(
            "studio_text",
            "Recent — 0.4 s since GUI delivery\n8.1 fps (arrival EMA)\n"
            "640 × 360 px"
        ),
        "line_crossing | bg mog2 focus moving",
        QT_TRANSLATE_NOOP(
            "studio_text",
            "Automatic policy\nRepaint target: 24 fps\nAnalysis target: 8 fps\n"
            "Processing pixel target: 230400 px"
        ),
    };
    constexpr const char* stream_inspector_labels[][3] {
        { QT_TRANSLATE_NOOP("studio_text", "Input delivery"),
          QT_TRANSLATE_NOOP("studio_text", "Input delivery (GUI arrival)"),
          "Eingangszustellung" },
        { QT_TRANSLATE_NOOP("studio_text", "Processed-result delivery"),
          QT_TRANSLATE_NOOP("studio_text", "Processed-result delivery"),
          "Ergebniszustellung" },
        { QT_TRANSLATE_NOOP("studio_text", "Last reported summary"),
          QT_TRANSLATE_NOOP(
              "studio_text", "Last reported summary (may predate edits)"
          ),
          "Letzte Zusammenfassung" },
        { QT_TRANSLATE_NOOP("studio_text", "Targets, not measured throughput"),
          QT_TRANSLATE_NOOP("studio_text", "Targets, not measured throughput"),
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
            item.label = form == 2
                ? QString::fromUtf8(stream_inspector_labels[i][form])
                : studio_text::tr(stream_inspector_labels[i][form]);
            item.value = studio_text::tr(stream_inspector[i]);
        } else {
            item.label = form == 2
                ? QString::fromUtf8(row.german)
                : studio_text::tr(form == 1 ? row.long_form : row.brief);
            item.value = studio_text::tr(row.value);
            item.unit = studio_text::tr(row.unit);
            item.detail = studio_text::tr(row.detail);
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
        item.detail = session ? studio_text::tr("No scored session")
                              : studio_text::tr("No sample");
    } else if (condition == sample_condition::stale && !session) {
        // One delivery path ages alone; input keeps arriving.
        readout_item& result = items[1];
        result.freshness = readout_freshness::stale;
        if (inspector)
            result.value = studio_text::tr(
                "Stale — 3.4 s since GUI delivery\n8.1 fps (arrival EMA)\n"
                "640 × 360 px"
            );
        else
            result.detail = studio_text::tr("arrival EMA · 3.4 s ago");
        items[0].freshness = readout_freshness::live;
    }
    return items;
}

QString sample_name(const sample_set set) {
    return set == sample_set::session ? studio_text::tr("Session HUD")
                                      : studio_text::tr("GUI observations");
}
} // namespace studio
