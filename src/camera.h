#ifndef GOLF_CAMERA_H
#define GOLF_CAMERA_H
#include "obstacles.h"
#define CAMERA_STEPS 60u
typedef struct { int32_t x,y; int16_t rotation; } CameraPose;
typedef struct { CameraPose poses[CAMERA_STEPS+1]; unsigned count; uint16_t flags; uint32_t metadata; } CameraPath;
int camera_path(CameraPath *out,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole);
int camera_frame(const CameraPath *path,unsigned step,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const CourseArt *art,const CoursePlacements *objects,uint16_t *land);
int camera_frame_timed(const CameraPath *path,unsigned step,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const CourseArt *art,const CoursePlacements *objects,uint32_t tick,uint16_t *land);
#endif
