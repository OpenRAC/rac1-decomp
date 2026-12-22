#ifndef PVARS_CAMERA_TRANSITION_H
#define PVARS_CAMERA_TRANSITION_H

/* The camera that flies between the arenas of Drek (start_camera_transition in l18_veldin2/rockets_and_platforms.c). */

/* The last argument of start_camera_transition */
enum TransitionKind {
    TRANSITION_PLAIN = 0,
    TRANSITION_WITH_HELP = 1 /* it shows the help about the countdown of the green lock while it flies */
};

/* What get_camera_transition_phase returns */
enum TransitionPhase {
    TRANSITION_PHASE_NONE = 0, /* also while it flies with the help */
    TRANSITION_PHASE_DARKENS = 1, /* the screen goes dark */
    TRANSITION_PHASE_FLIES = 2
};

#endif /* PVARS_CAMERA_TRANSITION_H */
