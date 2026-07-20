SET(SOURCES ui_comp_bar1.c
    ui_comp.c
    ui_Screen1.c
    ui_Screen2.c
    ui_Screen3.c
    ui_Screen4.c
    ui_Screen5.c
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_img_new_jnj_icon_to_use_2_png.c
    ui_img_1462243167.c
    ui_img_451667931.c
    ui_img_left_side_meter_new_screen_2_png.c
    ui_img_pointer_marker_icon_freeform_2_png.c
    ui_img_lock_screen_icon_cleaned_2_png.c
    ui_img_piston_head_refined_3_png.c
    ui_img_piston_bottom_refined_2_png.c
    ui_img_anvil_attached_image_2_png.c
    ui_img_anvil_firing_image_2_png.c
    ui_img_firing_in_progress_1_png.c)

add_library(ui ${SOURCES})
