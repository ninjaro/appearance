#ifndef STUDIO_SAMPLES_HPP
#define STUDIO_SAMPLES_HPP

#include "shared_ui/qt/readout_group.hpp"

#include <QList>
#include <QString>

namespace studio {
/// Stand-ins for host content. The Studio imports no host code; the samples
/// follow what the hosts actually supply: Kcuckoounter's Session HUD captions
/// (status, score, pickup interval, time) and Yodau's Processing readout GUI
/// observations (input and processed-result delivery, retained summary,
/// policy targets). Neither host measures decoder, algorithm or pipeline
/// rates, so no sample invents them.
enum class sample_set { session, stream };
enum class label_length { brief, long_form, german };

/// How a host would report its values right now.
enum class sample_condition { live, missing, stale };

/// Four readouts of @p set with labels of @p length. Missing reports one value
/// without a value, as the host does when no observation exists. Stale ages
/// one Yodau delivery path on its own (the other stays live); Kcuckoounter's
/// HUD has no stale state, so the session sample ignores it. @p inspector
/// gives Yodau's inspector texts (several lines per value) instead of the
/// short figures a strip or tile would need.
[[nodiscard]] QList<shared_ui::qt::readout_item> sample_items(
    sample_set set, label_length length, sample_condition condition,
    bool inspector = false
);

[[nodiscard]] QString sample_name(sample_set set);
} // namespace studio

#endif // STUDIO_SAMPLES_HPP
