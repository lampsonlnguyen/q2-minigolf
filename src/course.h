#ifndef GOLF_COURSE_H
#define GOLF_COURSE_H
#include <stddef.h>
#include <stdint.h>
#define COURSE_W 1280u
#define COURSE_H 1200u
#define COURSE_HOLES 18u
#define MAX_VERTICES 1024u
#define MAX_EDGES 2048u
typedef struct { int16_t x, y; } CoursePoint;
typedef struct { uint16_t a,b; uint32_t property; uint16_t material, flags; } CourseEdge;
typedef struct { int16_t x,y; uint32_t parameter[2],flags; } CourseTransportSlot;
typedef struct {
    size_t vertex_count, edge_count[2];
    CoursePoint vertices[MAX_VERTICES];
    CourseEdge edges[2][MAX_EDGES];
    uint8_t header[104];
    size_t tail_offset;
    CourseTransportSlot transport[16];
    uint16_t transport_mask;
    CoursePoint cup;
    double tee_x, tee_y, tee_min_x, tee_max_x;
    double world_x, world_y;
    int16_t rotation;
    unsigned has_playfield;
} CourseHole;
/* All inputs are original extracted course data/index. Returns 0 on success. */
int course_hole(const uint8_t *data,size_t dn,const uint8_t *index,size_t in,unsigned hole,CourseHole *out);
/* Decode one map scanline into RGB565, top-down, without allocating a full map. */
int course_row(const uint8_t *data,size_t dn,const uint8_t *index,size_t in,unsigned y,uint16_t out[COURSE_W]);
/* Geometry coordinates are y-up. World map pixels are y-down. */
void course_world(const CourseHole *h,double x,double y,double *wx,double *wy);
int course_pixel(const uint8_t *data,size_t dn,const uint8_t *index,size_t in,unsigned x,unsigned y,uint16_t *out);
/* Raw original 16.16-compatible header words, not assigned physical units. */
int course_physics_words(const CourseHole *h,uint32_t out[5]);
/* Directed region lookup; -1 means ambiguous/boundary. */
int course_surface(const CourseHole *h,double x,double y);
/* Original slope byte: eight directions, observed grade codes 0, 8, 15.
 * Returns 1 for a recognized code and a provisional acceleration vector. */
int course_slope(int material,double *ax,double *ay);
#define COURSE_WATER 6
/* Earliest directed center crossing into material along a segment.
 * Returns a fraction in [0,1], or 2 if no entry. */
double course_region_entry(const CourseHole *h,int material,double x,double y,double dx,double dy);
/* Original material 0x30..0x3f encodes an object-table index. */
int course_trigger_index(int material);
/* Supported transport families, with unverified parameters left inactive. */
int course_transport_kind(const CourseTransportSlot *s);
/* Return 1 absolute, 2 relative, 0 unsupported or unsafe destination. */
int course_transport_target(const CourseHole *h,unsigned slot,double x,double y,double *tx,double *ty);
/* Find earliest valid transport before limit; return 2 when none. */
double course_transport_entry(const CourseHole *h,double x,double y,double dx,double dy,double limit,double *tx,double *ty,int *kind);
int course_wall(const CourseEdge *e);
#endif
