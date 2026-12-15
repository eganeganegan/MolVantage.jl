#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#  if defined(MOLVANTAGE_CORE_BUILD)
#    define MOLVANTAGE_API __declspec(dllexport)
#  else
#    define MOLVANTAGE_API __declspec(dllimport)
#  endif
#else
#  define MOLVANTAGE_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define MOLVANTAGE_API_VERSION 7

typedef void (*molvantage_scene_changed_callback)(void* user_data);

MOLVANTAGE_API int molvantage_api_version(void);
MOLVANTAGE_API void molvantage_set_active_scene(void* scene);
MOLVANTAGE_API void molvantage_set_scene_changed_callback(molvantage_scene_changed_callback callback, void* user_data);
MOLVANTAGE_API size_t molvantage_active_atom_count(void);
MOLVANTAGE_API size_t molvantage_active_bond_count(void);
MOLVANTAGE_API size_t molvantage_object_count(void);
MOLVANTAGE_API uint64_t molvantage_object_id_at(size_t index);
MOLVANTAGE_API uint64_t molvantage_active_object_id(void);
MOLVANTAGE_API uint64_t molvantage_load_structure(const char* path);
MOLVANTAGE_API int molvantage_close_object(uint64_t object_id);
MOLVANTAGE_API int molvantage_set_active_object(uint64_t object_id);
MOLVANTAGE_API const char* molvantage_object_name(uint64_t object_id);
MOLVANTAGE_API size_t molvantage_object_atom_count(uint64_t object_id);
MOLVANTAGE_API size_t molvantage_object_bond_count(uint64_t object_id);
/* Copies xyz triples and stable IDs into caller-owned arrays. Capacity is in atoms. */
MOLVANTAGE_API int molvantage_copy_object_atoms(uint64_t object_id, double* coordinates,
                                     uint64_t* atom_ids, size_t capacity);
/* Supported fields: name, identity. Returned strings follow the usual thread-local lifetime. */
MOLVANTAGE_API const char* molvantage_object_atom_field(uint64_t object_id, size_t index, const char* field);
MOLVANTAGE_API int molvantage_object_visible(uint64_t object_id);
MOLVANTAGE_API int molvantage_set_object_visible(uint64_t object_id, int visible);
/* Opacity is finite and in [0, 1]. Visibility remains a separate property. */
MOLVANTAGE_API int molvantage_object_opacity(uint64_t object_id, double* result);
MOLVANTAGE_API int molvantage_set_object_opacity(uint64_t object_id, double opacity);
/* Frame indices are zero-based. Cell has nine doubles (three basis vectors). */
MOLVANTAGE_API int molvantage_attach_trajectory(uint64_t object_id, const char* path);
MOLVANTAGE_API int molvantage_set_trajectory_frame(uint64_t object_id, size_t index);
/* A static structure returns count 0. Missing time is NaN; no cell is all zeros. */
MOLVANTAGE_API int molvantage_trajectory_state(uint64_t object_id, size_t* count, size_t* index,
                                    double* time_ps, double* cell);
/* Copy xyz triples without changing the displayed frame. Capacity is in atoms. */
MOLVANTAGE_API int molvantage_copy_trajectory_frame(uint64_t object_id, size_t index,
                                         double* coordinates, size_t capacity);
MOLVANTAGE_API int molvantage_set_object_representation(uint64_t object_id, const char* representation);
MOLVANTAGE_API int molvantage_set_object_color_scheme(uint64_t object_id, const char* color_scheme);
/* Copies RGB triples in topology order. component_count counts floats, not atoms. */
MOLVANTAGE_API int molvantage_set_object_atom_colors(uint64_t object_id, const float* rgb, size_t component_count);
MOLVANTAGE_API const char* molvantage_object_representation(uint64_t object_id);
MOLVANTAGE_API const char* molvantage_object_color_scheme(uint64_t object_id);
MOLVANTAGE_API int molvantage_set_active_representation(const char* representation);
MOLVANTAGE_API int molvantage_set_active_color_scheme(const char* color_scheme);
MOLVANTAGE_API const char* molvantage_active_representation(void);
MOLVANTAGE_API const char* molvantage_active_color_scheme(void);
MOLVANTAGE_API int molvantage_has_selection(void);
MOLVANTAGE_API uint64_t molvantage_selected_object_id(void);
MOLVANTAGE_API uint64_t molvantage_selected_atom_id(void);
MOLVANTAGE_API int molvantage_selected_atom_serial(void);
MOLVANTAGE_API int molvantage_selected_atom_residue_id(void);
MOLVANTAGE_API const char* molvantage_selected_atom_name(void);
MOLVANTAGE_API const char* molvantage_selected_atom_element(void);
MOLVANTAGE_API const char* molvantage_selected_atom_residue_name(void);
MOLVANTAGE_API const char* molvantage_selected_atom_chain(void);
MOLVANTAGE_API int molvantage_measure_distance(uint64_t object_id, uint64_t first_atom_id,
                                     uint64_t second_atom_id, double* result);
MOLVANTAGE_API int molvantage_measure_angle(uint64_t object_id, uint64_t first_atom_id,
                                  uint64_t vertex_atom_id, uint64_t third_atom_id, double* result);
MOLVANTAGE_API int molvantage_measure_dihedral(uint64_t object_id, uint64_t first_atom_id,
                                     uint64_t second_atom_id, uint64_t third_atom_id,
                                     uint64_t fourth_atom_id, double* result);
MOLVANTAGE_API int molvantage_radius_of_gyration(uint64_t object_id, double* result);
MOLVANTAGE_API const char* molvantage_get_last_error(void);

#ifdef __cplusplus
}
#endif
