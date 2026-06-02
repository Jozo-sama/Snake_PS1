    opt m+,l.,c+
    section data ;store the array in the section data

    global tim_my_image
tim_my_image:
    incbin 'card.tim'

    global body_bl_tim
body_bl_tim:
    incbin 'body_bl.tim'

    global body_br_tim
body_br_tim:
    incbin 'body_br.tim'

    global body_tl_tim
body_tl_tim:
    incbin 'body_tl.tim'

    global body_tr_tim
body_tr_tim:
    incbin 'body_tr.tim'

    global pomme_tim
pomme_tim:
    incbin 'pomme.tim'

    global body_vertical_tim
body_vertical_tim:
    incbin 'body_v.tim'

    global head_left_tim
head_left_tim:
    incbin 'head_l.tim'

    global head_right_tim
head_right_tim:
    incbin 'head_r.tim'

    global head_up_tim
head_up_tim:
    incbin 'head_u.tim'

    global tail_down_tim
tail_down_tim:
    incbin 'tail_d.tim'

    global tail_left_tim
tail_left_tim:
    incbin 'tail_l.tim'

    global tail_right_tim
tail_right_tim:
    incbin 'tail_r.tim'

    global tail_up_tim
tail_up_tim:
    incbin 'tail_u.tim'

    global head_down_tim
head_down_tim:
    incbin 'head_d.tim'

    global body_horizontal_tim
body_horizontal_tim:
    incbin 'body_h.tim'

    global background_tim
background_tim:
    incbin 'back.tim'

