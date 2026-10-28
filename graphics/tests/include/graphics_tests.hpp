#ifndef SHARED_UI_GRAPHICS_TESTS_HPP
#define SHARED_UI_GRAPHICS_TESTS_HPP
#include <QObject>

class graphics_tests final : public QObject {
    Q_OBJECT
private slots:
    static void initTestCase();
    static void shared_views_use_one_service_and_one_raster();
    static void strict_size_and_dpr_reject_insufficient_pixels();
    static void hide_restore_and_withdraw_one_consumer();
    static void stale_in_flight_source_is_rejected();
    static void destroyed_binding_retires_in_flight_work();
    static void geometry_and_source_callbacks_can_retire_widgets();
    static void explicit_prefetch_preserves_required_admission();
    static void failures_missing_elements_and_service_retirement();
    static void retired_binding_updates_local_intent();
    static void retired_view_events_remain_unavailable();
    static void retired_intent_still_rejects_invalid_geometry();
    static void retirement_can_reenter_or_destroy_data();
    static void retirement_can_reenter_or_destroy();
    static void view_fit_material_placeholder_and_viewport();
    static void rapid_resize_and_dpi_invalidation();
    static void invalid_native_requests_preserve_current_intent();
    static void overlapping_prefetch_preserves_required_size();
    static void display_projection_checks_quality_without_mutating_pixels();
    static void renderer_matches_reference_and_preserves_snapshots();
    static void publication_can_retarget_or_destroy_data();
    static void publication_can_retarget_or_destroy();
};
#endif
