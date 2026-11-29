#ifndef SHARED_UI_TESTS_HPP
#define SHARED_UI_TESTS_HPP

#include <QObject>

class shared_ui_tests final : public QObject {
    Q_OBJECT
private slots:
    static void initTestCase();
    static void story_controls_receive_native_input();
    static void story_page_keeps_dark_ink_in_touch_scroll();
    static void horizontal_touch_scroll_keeps_items_reachable();
    static void choice_cards_keep_host_content();
    static void shared_flow_wraps_and_clears();
    static void touch_controls_are_scoped_and_interactive();
    static void touch_presentation_restores_host_overrides();
    static void touch_roles_follow_late_children_and_nested_scopes();
    static void fonts_load_provider_data_and_retry();
    static void rotated_master_uses_smooth_single_transform_data();
    static void rotated_master_uses_smooth_single_transform();
    static void item_geometry_bounds_all_orientations();
    static void item_geometry_keeps_supplied_aspect();
    static void item_scene_layers_and_painter_state();
    static void item_scene_annotations_fallbacks_and_variants();
    static void scene_transition_keeps_native_controls_and_layers();
    static void scene_transition_retargets_and_finishes_once();
    static void scene_transition_validates_and_survives_reentrancy();
    static void control_overlay_composes_without_replacing_content();
    static void adaptive_surface_preserves_content_and_permissions();
    static void adaptive_surface_repeated_layout_and_scopes();
    static void adaptive_surface_teardown_is_safe();
    static void adaptive_surface_measurement_is_reversible();
    static void adaptive_surface_undersized_touch_targets();
    static void adaptive_surface_android_uses_touch_window();
    static void settings_compound_rows_follow_profile();
    static void editor_scroll_retains_draft_and_footer();
    static void editor_footer_follows_platform();
    static void toolbar_touch_targets_restore_native_size();
    static void answer_panel_composes_host_widgets();
    static void answer_panel_preserves_exact_editors_and_focus();
    static void answer_panel_feedback_is_presentation_only();
    static void answer_panel_replaces_and_owns_editors();
    static void native_toolbar_keeps_native_ownership();
    static void native_toolbar_tracks_action_changes();
    static void native_toolbar_restores_system_and_glyphs();
    static void native_toolbar_lifetimes_are_bounded();

    static void appearance_filters_materials_and_variants();
    static void appearance_preserves_unavailable_choices();
    static void editor_correlates_asynchronous_saves();
    static void editor_reverts_trials_on_lifecycle_changes();
    static void editor_owns_and_invalidates_previews();
    static void editor_filters_actual_cards();
    static void native_children_follow_palette_and_font();
    static void felt_uses_host_surface();

    static void tokens_replace_in_one_pass();
    static void tokens_keep_unknown_placeholders();
    static void tokens_do_not_rescan_values();
    static void colors_mix_and_format_for_style_sheets();
    static void fonts_skip_missing_files_and_fall_back();
    static void fonts_pick_first_known_family();
    static void icons_fall_back_to_style();

    static void materials_follow_profile();
    static void contrast_matches_wcag();
    static void system_tokens_follow_palette();
    static void readout_variants_follow_profile();
    static void readout_items_are_named_and_focusable();
    static void readout_hidden_labels_keep_names();
    static void readout_freshness_reaches_names();
    static void readout_strip_stays_inside_its_height();
    static void readout_tiles_fill_columns();
    static void readout_mirrors_right_to_left();
    static void readout_empty_has_no_items();
    static void readout_groups_are_independent();
    static void readout_inspector_ages_values_alone();
    static void readout_updates_all_fields_without_replacing_cells();

    static void status_colors_are_readable();
    static void action_group_keeps_every_action_reachable();
    static void action_group_compact_follows_priority();
    static void action_group_follows_host_actions();
    static void action_group_survives_owned_actions();
    static void action_pills_fall_back_on_system();
    static void action_group_presents_slot_commands();
    static void action_group_updates_after_layout_and_icon_changes();
    static void action_toolbar_preserves_metadata_and_mobile_policy();
    static void stepper_clamps_and_steps();
    static void stepper_mirrors_arrow_keys();
    static void toggle_switch_is_a_check_box();
    static void settings_section_reports_host_errors();
    static void settings_errors_restore_host_metadata();
    static void settings_forms_wrap_hide_and_own_fields();
    static void readable_on_reaches_contrast();
    static void glyph_icons_render();

    static void appearance_overrides_follow_presets();
    static void appearance_preset_change_is_undoable();
    static void appearance_obsolete_choice_is_kept();
    static void appearance_keeps_foreign_entries();
    static void appearance_unavailable_family_is_read_only();
    static void appearance_storage_tolerates_bad_values();
    static void appearance_scopes_are_separate();
    static void presentation_windows_and_previews_are_independent();
    static void presentation_restores_native_and_local_overrides();
    static void presentation_tracks_children_roles_and_native_palette();
    static void presentation_respects_owned_components_and_android();
    static void presentation_lifetime_is_bounded_by_its_window();
    static void material_resources_are_provider_owned();

    static void editor_lists_only_declared_families();
    static void editor_cards_edit_overrides();
    static void editor_preset_change_offers_undo();
    static void editor_save_reports_outcome();
    static void editor_trial_is_revertible();
    static void editor_dialog_commits_and_closes();
    static void editor_phone_opens_details();
    static void editor_reports_obsolete_choices();
    static void editor_panel_retains_draft_through_promotion();
    static void editor_panel_requests_leave_decisions_to_host();
    static void editor_panel_handles_retirement_during_promotion();
    static void status_strip_uses_explicit_fields();
    static void status_strip_measures_before_layout();
    static void status_strip_preserves_control_and_scope();
    static void carousel_empty_single_and_count_changes();
    static void carousel_reentrant_callbacks_retire_old_results();
    static void carousel_callbacks_can_destroy_owner();
    static void carousel_pending_results_visibility_and_dpi();
    static void carousel_keyboard_material_and_rtl();
    static void carousel_default_prefetch_loads_adjacent_images();
    static void carousel_disabled_prefetch_only_loads_visible_images();
    static void carousel_provider_window_releases_departed_images_data();
    static void carousel_provider_window_releases_departed_images();
    static void carousel_changing_prefetch_preserves_visible_images();
    static void carousel_supplied_images_survive_window_navigation();
    static void carousel_geometry_requests_use_settled_dimensions_data();
    static void carousel_geometry_requests_use_settled_dimensions();
    static void carousel_navigation_controls_expose_accessible_semantics();
    static void carousel_visible_images_expose_host_accessible_names();
};
#endif
