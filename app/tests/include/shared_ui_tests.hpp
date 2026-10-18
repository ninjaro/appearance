#ifndef SHARED_UI_TESTS_HPP
#define SHARED_UI_TESTS_HPP

#include <QObject>

class shared_ui_tests final : public QObject {
    Q_OBJECT
private slots:
    void tokens_replace_in_one_pass();
    void tokens_keep_unknown_placeholders();
    void tokens_do_not_rescan_values();
    void colors_mix_and_format_for_style_sheets();
    void fonts_skip_missing_files_and_fall_back();
    void fonts_pick_first_known_family();
    void icons_fall_back_to_style();
};
#endif
