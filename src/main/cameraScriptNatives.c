#include "common.h"
#include "shared.h"
#include "main/sb_vm.h"

typedef int s32;

/* Script arguments are scaled by 1/100 before they reach the camera code. */
#define SCRIPT_CAMERA_SCALE 0.01

struct SbThread;
s32 vmArgGet(struct SbThread *thread, s32 argIndex);
void cameraBlendDefaultSet(s32 curve, s32 frames);

/* Native "DefMov": sets the default blend between cameras that have no pair record (curve, frames). */
s32 scriptCameraDefMov(struct SbThread *scriptHandle) {
    s32 curve;
    s32 frames;

    curve = vmArgGet(scriptHandle, 1);
    frames = vmArgGet(scriptHandle, 2);
    cameraBlendDefaultSet(curve, frames);
    return 1;
}

void cameraBlendPairSet(s32 cameraA, s32 cameraB, s32 curve, s32 frames);

/* Native "Mov": sets the blend (curve, frames) between cameras a and b, given from 1 and made 0-based. */
s32 scriptCameraMov(struct SbThread *scriptHandle) {
    s32 cameraA;
    s32 cameraB;
    s32 curve;
    s32 frames;

    cameraA = vmArgGet(scriptHandle, 1) - 1;
    cameraB = vmArgGet(scriptHandle, 2) - 1;
    curve = vmArgGet(scriptHandle, 3);
    frames = vmArgGet(scriptHandle, 4);
    cameraBlendPairSet(cameraA, cameraB, curve, frames);
    return 1;
}

void cameraEntryOpen(s32 entryIndex, s32 motionKind);

/* Native "Start": opens camera entry n for editing (n made 0-based), resets it to the defaults and sets its motion kind. */
s32 scriptCameraStart(struct SbThread *scriptHandle) {
    s32 entryIndex;
    s32 motionKind;

    entryIndex = vmArgGet(scriptHandle, 1) - 1;
    motionKind = vmArgGet(scriptHandle, 2);
    cameraEntryOpen(entryIndex, motionKind);
    return 1;
}

void cameraEntryClose(void);

/* Native "Exit": closes the entry that "Start" opened. */
s32 scriptCameraExit(void) {
    cameraEntryClose();
    return 1;
}

void cameraEntrySetRecordId(s32 recordId);

/* Native "Line": sets the record id (path block or guide mesh) of the entry (script value made 0-based). */
s32 scriptCameraLine(struct SbThread *scriptHandle) {
    s32 recordNumber;

    recordNumber = vmArgGet(scriptHandle, 1);
    cameraEntrySetRecordId(recordNumber - 1);
    return 1;
}

void cameraEntrySetRecordIdPositive(s32 recordId);

/* Native "CamID": sets the record id of the entry from the script value. */
s32 scriptCameraCamId(struct SbThread *scriptHandle) {
    s32 recordId;

    recordId = vmArgGet(scriptHandle, 1);
    cameraEntrySetRecordIdPositive(recordId);
    return 1;
}

double dpmul(double value, double factor);
float dptofp(double value);
void cameraEntrySetPosition(float x, float y, float z);

/* Native "Pos": the camera position of the entry from three script values, each scaled by SCRIPT_CAMERA_SCALE. */
s32 scriptCameraSetPosition(struct SbThread *scriptHandle) {
    float x;
    float y;
    float z;

    x = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    y = dptofp(dpmul((float) vmArgGet(scriptHandle, 2), SCRIPT_CAMERA_SCALE));
    z = dptofp(dpmul((float) vmArgGet(scriptHandle, 3), SCRIPT_CAMERA_SCALE));
    cameraEntrySetPosition(x, y, z);
    return 1;
}

void cameraEntrySetAngleYZ(float yaw, float roll);

/* Native "AngYZ": yaw and roll of the entry (the pitch becomes 0), scaled. */
s32 scriptCameraSetAngleYZ(struct SbThread *scriptHandle) {
    float yaw;
    float roll;

    yaw = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    roll = dptofp(dpmul((float) vmArgGet(scriptHandle, 2), SCRIPT_CAMERA_SCALE));
    cameraEntrySetAngleYZ(yaw, roll);
    return 1;
}

void cameraEntrySetAngles(float pitch, float yaw, float roll);

/* Native "AngXYZ": pitch, yaw and roll of the entry, scaled. */
s32 scriptCameraSetAngleXYZ(struct SbThread *scriptHandle) {
    float pitch;
    float yaw;
    float roll;

    pitch = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    yaw = dptofp(dpmul((float) vmArgGet(scriptHandle, 2), SCRIPT_CAMERA_SCALE));
    roll = dptofp(dpmul((float) vmArgGet(scriptHandle, 3), SCRIPT_CAMERA_SCALE));
    cameraEntrySetAngles(pitch, yaw, roll);
    return 1;
}

void cameraEntrySetOffsetLength(float offsetLength);

/* Native "Len": the offset length of the entry (distance of kind 2, offset of kind 3), scaled. */
s32 scriptCameraSetLength(struct SbThread *scriptHandle) {
    float length;

    length = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    cameraEntrySetOffsetLength(length);
    return 1;
}

void cameraEntryLockX(float value);

/* Native "LockX": locks the x of the camera position to a scaled value. */
s32 scriptCameraLockX(struct SbThread *scriptHandle) {
    float lockValue;

    lockValue = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    cameraEntryLockX(lockValue);
    return 1;
}

void cameraEntryLockY(float value);

/* Native "LockY": locks the y of the camera position to a scaled value. */
s32 scriptCameraLockY(struct SbThread *scriptHandle) {
    float lockValue;

    lockValue = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    cameraEntryLockY(lockValue);
    return 1;
}

void cameraEntryLockZ(float value);

/* Native "LockZ": locks the z of the camera position to a scaled value. */
s32 scriptCameraLockZ(struct SbThread *scriptHandle) {
    float lockValue;

    lockValue = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    cameraEntryLockZ(lockValue);
    return 1;
}

void cameraEntrySetLookAtOffset(float x, float y, float z);

/* Native "Act": the look-at offset of the entry (an offset from the player position, not a speed), scaled. */
s32 scriptCameraSetLookAtOffset(struct SbThread *scriptHandle) {
    float x;
    float y;
    float z;

    x = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    y = dptofp(dpmul((float) vmArgGet(scriptHandle, 2), SCRIPT_CAMERA_SCALE));
    z = dptofp(dpmul((float) vmArgGet(scriptHandle, 3), SCRIPT_CAMERA_SCALE));
    cameraEntrySetLookAtOffset(x, y, z);
    return 1;
}

void cameraEntrySetAimLimits(float pitchMin, float pitchMax, float yawMin, float yawMax);

/* Native "Limit": the pitch and yaw limits of the aim (pitch min, pitch max, yaw min, yaw max), scaled. */
s32 scriptCameraSetLimit(struct SbThread *scriptHandle) {
    float pitchMin;
    float pitchMax;
    float yawMin;
    float yawMax;

    pitchMin = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    pitchMax = dptofp(dpmul((float) vmArgGet(scriptHandle, 2), SCRIPT_CAMERA_SCALE));
    yawMin = dptofp(dpmul((float) vmArgGet(scriptHandle, 3), SCRIPT_CAMERA_SCALE));
    yawMax = dptofp(dpmul((float) vmArgGet(scriptHandle, 4), SCRIPT_CAMERA_SCALE));
    cameraEntrySetAimLimits(pitchMin, pitchMax, yawMin, yawMax);
    return 1;
}

void cameraEntrySetFov(float fov);

/* Native "Pers": the field of view of the entry, scaled. */
s32 scriptCameraSetFov(struct SbThread *scriptHandle) {
    cameraEntrySetFov(dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE)));
    return 1;
}

void cameraEntrySetLeadDistance(float leadDistance);

/* Native "Front": the lead distance of the view point of the entry, scaled. */
s32 scriptCameraSetLeadDistance(struct SbThread *scriptHandle) {
    cameraEntrySetLeadDistance(dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE)));
    return 1;
}

void cameraEntrySetFlags(s32 value);

/* Native "Mode": sets the flags byte of the entry (bit 0: kind 1 aims along its key path). */
s32 scriptCameraSetEntryFlags(struct SbThread *scriptHandle) {
    s32 entryFlags;

    entryFlags = vmArgGet(scriptHandle, 1);
    cameraEntrySetFlags(entryFlags);
    return 1;
}

void cameraEntrySetFocusBand(s32 cameraParamSlot, s32 alpha, s32 passes, s32 count, float centre, float length);

/* Native "FocusA": sets focus band 0 (centre, alpha, passes, length, count). */
s32 scriptCameraSetFocusA(struct SbThread *scriptHandle) {
    float centre;
    float length;
    unsigned char alpha;
    unsigned char passes;
    unsigned char count;

    centre = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    alpha = vmArgGet(scriptHandle, 2);
    passes = vmArgGet(scriptHandle, 3);
    length = dptofp(dpmul((float) vmArgGet(scriptHandle, 4), SCRIPT_CAMERA_SCALE));
    count = vmArgGet(scriptHandle, 5);
    /* kept: the cast gives the call the argument layout of cameraEntrySetFocusBand (src/main/scriptedCamera.c). */
    ((void (*)(s32, float, s32, s32, s32, float)) cameraEntrySetFocusBand)(0, centre, alpha, passes, count, length);
    return 1;
}

/* Native "FocusB": sets focus band 1 (centre, alpha, passes, length, count). */
s32 scriptCameraSetFocusB(struct SbThread *scriptHandle) {
    float centre;
    float length;
    unsigned char alpha;
    unsigned char passes;
    unsigned char count;

    centre = dptofp(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE));
    alpha = vmArgGet(scriptHandle, 2);
    passes = vmArgGet(scriptHandle, 3);
    length = dptofp(dpmul((float) vmArgGet(scriptHandle, 4), SCRIPT_CAMERA_SCALE));
    count = vmArgGet(scriptHandle, 5);
    /* kept: the cast gives the call the argument layout of cameraEntrySetFocusBand (src/main/scriptedCamera.c). */
    ((void (*)(s32, float, s32, s32, s32, float)) cameraEntrySetFocusBand)(1, centre, alpha, passes, count, length);
    return 1;
}

void cameraMeshSelect(s32 keepId);

/* Native "Chgid": switches the camera mesh to the record group 0x600 with that keep id (nothing is loaded). */
s32 scriptCameraSelectMesh(struct SbThread *scriptHandle) {
    s32 keepId;

    keepId = vmArgGet(scriptHandle, 1);
    cameraMeshSelect(keepId);
    return 1;
}

void cameraSetRollOffset(float rollOffset);

/* Native "RotZ": the roll offset added to the camera in every field frame: a script value in hundredths of a degree, scaled by SCRIPT_CAMERA_SCALE and by a degrees-to-radians factor. */
void scriptCameraSetRollOffset(struct SbThread *scriptHandle) {
    cameraSetRollOffset(
        dptofp(dpmul(dpmul((float) vmArgGet(scriptHandle, 1), SCRIPT_CAMERA_SCALE), 0.017453279346227646)));
}

struct CameraModeFlags {
    unsigned char curve;
    unsigned char frames;
    unsigned char unmodeled_02[2];
};

s32 VM_PLUGIN_CNT_GET();
void cameraSetMode(s32 mode);
void cameraTablesClear(void);
void cameraBlendStart(struct CameraModeFlags *flags);
static struct CameraModeFlags sCameraModeFlags;

/* Native "Cfcam": sets the camera mode and, from the optional frames and curve arguments, the blend pair
   (sCameraModeFlags); mode -1 also clears the camera tables. */
s32 scriptCameraConfig(struct SbThread *scriptHandle) {
    s32 cameraMode;

    if ((VM_PLUGIN_CNT_GET() <= 0) || (VM_PLUGIN_CNT_GET(scriptHandle) >= 4)) {
        return 0;
    }
    cameraMode = vmArgGet(scriptHandle, 1);
    cameraSetMode(cameraMode);
    if (cameraMode == -1) {
        cameraTablesClear();
    }
    if (VM_PLUGIN_CNT_GET(scriptHandle) >= 3) {
        sCameraModeFlags.curve = vmArgGet(scriptHandle, 3);
    } else {
        sCameraModeFlags.curve = 0;
    }
    if (sCameraModeFlags.curve != 0) {
        sCameraModeFlags.frames = vmArgGet(scriptHandle, 2);
    } else {
        sCameraModeFlags.frames = 0;
    }
    cameraBlendStart(&sCameraModeFlags);
    return 1;
}



s32 cameraMarkCut();

/* Native "MovSignal": sets the previous camera index to -1, a one-frame cut (cameraMarkCut). */
s32 scriptCameraMovSignal(void) {
    cameraMarkCut();
    return 1;
}

/* Native "MovBlur": does nothing and returns 1. */
s32 scriptCameraMovBlur(void) {
    return 1;
}

/* Native "Focus": does nothing and returns 1. */
s32 scriptCameraFocus(void) {
    return 1;
}

int scriptCameraDefMov();
int scriptCameraMov();
int scriptCameraStart();
int scriptCameraExit();
int scriptCameraLine();
int scriptCameraCamId();
int scriptCameraSetPosition();
int scriptCameraSetAngleYZ();
int scriptCameraSetAngleXYZ();
int scriptCameraSetLength();
int scriptCameraLockX();
int scriptCameraLockY();
int scriptCameraLockZ();
int scriptCameraSetLookAtOffset();
int scriptCameraSetLimit();
int scriptCameraSetFov();
int scriptCameraSetLeadDistance();
int scriptCameraSetEntryFlags();
int scriptCameraSetFocusA();
int scriptCameraSetFocusB();
int scriptCameraSelectMesh();
int scriptCameraConfig();

/* Native table of the "cam" module: script name, function, argument counts; two zero entries end it. */
SbNativeMethod gCameraNativeMethods[28] = {
    { "DefMov", scriptCameraDefMov, { 2, 0, 0, 0 } },
    { "Mov", scriptCameraMov, { 4, 0, 0, 0 } },
    { "Start", scriptCameraStart, { 2, 0, 0, 0 } },
    { "Exit", scriptCameraExit, { 0, 0, 0, 0 } },
    { "Line", scriptCameraLine, { 1, 0, 0, 0 } },
    { "CamID", scriptCameraCamId, { 1, 0, 0, 0 } },
    { "Pos", scriptCameraSetPosition, { 3, 0, 0, 0 } },
    { "AngYZ", scriptCameraSetAngleYZ, { 2, 0, 0, 0 } },
    { "AngXYZ", scriptCameraSetAngleXYZ, { 3, 0, 0, 0 } },
    { "Len", scriptCameraSetLength, { 1, 0, 0, 0 } },
    { "LockX", scriptCameraLockX, { 1, 0, 0, 0 } },
    { "LockY", scriptCameraLockY, { 1, 0, 0, 0 } },
    { "LockZ", scriptCameraLockZ, { 1, 0, 0, 0 } },
    { "Act", scriptCameraSetLookAtOffset, { 3, 0, 0, 0 } },
    { "Limit", scriptCameraSetLimit, { 4, 0, 0, 0 } },
    { "Pers", scriptCameraSetFov, { 1, 0, 0, 0 } },
    { "Front", scriptCameraSetLeadDistance, { 1, 0, 0, 0 } },
    { "Mode", scriptCameraSetEntryFlags, { 1, 0, 0, 0 } },
    { "FocusA", scriptCameraSetFocusA, { 5, 0, 0, 0 } },
    { "FocusB", scriptCameraSetFocusB, { 5, 0, 0, 0 } },
    { "Chgid", scriptCameraSelectMesh, { 1, 0, 0, 0 } },
    { "RotZ", scriptCameraSetRollOffset, { 1, 0, 0, 0 } },
    { "Cfcam", scriptCameraConfig, { 0, 0, 0, 0 } },
    { "MovSignal", scriptCameraMovSignal, { 0, 0, 0, 0 } },
    { "MovBlur", scriptCameraMovBlur, { 2, 0, 0, 0 } },
    { "Focus", scriptCameraFocus, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
};

/* Registers gCameraNativeMethods with the script VM under the module name "cam". */
void cameraRegisterNativeOwner(void) {
    sbNativeOwnerAdd("cam", gCameraNativeMethods);
}
