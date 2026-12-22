#ifndef PVARS_CAMERA_TRIGGER_H
#define PVARS_CAMERA_TRIGGER_H

/* Moby.command of a camera trigger (737, camera_scene_trigger_update in shared/gold_bolts_and_teleporters.c). Its vars
   are CameraTriggerVars in pvars/novalis.h. */
enum CameraTriggerCommand {
    CAMERA_TRIGGER_OFF = 0, /* set to this, the scene ends; the trigger does it too when its time is over */
    CAMERA_TRIGGER_STARTS = 1 /* another moby starts the scene, and it goes on as long as this is set */
};

#endif /* PVARS_CAMERA_TRIGGER_H */
