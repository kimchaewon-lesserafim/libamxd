/****************************************************************************
**
** Copyright (c) 2020 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#if !defined(__AMXD_OBJECT_H__)
#define __AMXD_OBJECT_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_common.h>
#include <amxd/amxd_object_hierarchy.h>
#include <amxd/amxd_object_function.h>
#include <amxd/amxd_object_parameter.h>
#include <amxd/amxd_object_action.h>

/**
   @file
   @brief
   Ambiorix Data Model API header file
 */

/**
   @ingroup amxd_data_model
   @defgroup amxd_object Objects
 */

/**
   @ingroup amxd_object
   @brief
   Helper macro for iterating object content

   This helper macro can iterator over:
   - all parameters of an object, specify parameter as type
   - all functions of an object, specifiy function as type
   - all instances of an template object, specify instance as type
   - all child objects of an object, specify object as type

   The iterator should not be declared.

   The iterator can be converted to the correct type using
   amxc_llist_it_get_data macro.

   @param type can be one of [parameter, function, child, instance]
   @param it a linked list iterator
   @param object the object
 */
#define amxd_object_for_each(type, it, object) \
    for(amxc_llist_it_t *it = amxd_object_first_ ## type(object), \
        *_next = amxc_llist_it_get_next(it); \
        it; \
        it = _next, \
        _next = amxc_llist_it_get_next(it))

/**
   @ingroup amxd_object

   @brief
   Name format flag - default behavior

   - @ref amxd_object_get_name
   - @ref amxd_object_get_path
 */
#define AMXD_OBJECT_NAMED           0x00

/**
   @ingroup amxd_object

   @brief
   Name format flag - use index for instance objects

   - @ref amxd_object_get_name
   - @ref amxd_object_get_path
 */
#define AMXD_OBJECT_INDEXED         0x01

/**
   @ingroup amxd_object

   @brief
   Name format flag - set name or index of instrance objects between '[' and  ']'

   - @ref amxd_object_get_name
   - @ref amxd_object_get_path
 */
#define AMXD_OBJECT_EXTENDED        0x02

#define AMXD_OBJECT_REGEXP          0x04

/**
   @ingroup amxd_object
   @brief
   Data model object constructor function

   Allocates memory for a new data model object and initializes the object.

   The following object types can be created with this function:
   - singelton objects
   - template objects
   - mib objects

   Instances of template objects must be created with the function
   @ref amxd_object_new_instance

   To be able to create a new object a valid name must be given.

   All attributes are set to 0 (read_only, private, persistent, locked)

   The newly created object is not added to the data model tree automatically.
   You can add the new object in the data model by using the function
   @ref amxd_object_add_object

   @param object pointer to an object pointer. The address of the new allocated
                 object is stored in this pointer.
   @param type the object type that needs to be created. this can be one of
               @ref amxd_object_singleton, @ref amxd_object_template,
               @ref amxd_object_mib
   @param name A valid object name. Valid object names do not start with a numeric
               character, do not contain punctation characters or spaces, execpt
               '-' and '_'

   @return
   amxd_status_ok when the object is created, or another status code when
   failed creating the object
 */
amxd_status_t amxd_object_new(amxd_object_t **object,
                              const amxd_object_type_t type,
                              const char *name);

/**
   @ingroup amxd_object
   @brief
   Data model object constructor function

   Creates a new instance of a template object. When passing a NULL pointer
   for the name, the name is the same as the index (but in string format).
   When passing 0 for the index. the next index is taken.

   To be able to create a new object a valid name must be given or NULL.

   The name and index (if given) must be unique in the context of the template
   object - no other instance can exist with the same name or index.

   The instance inherts all attributes from the template object, all functions
   of the template object (except template only functions).

   The newly created object will have as parent the template object.

   @param object pointer to an object pointer. The address of the new allocated
                 object is stored in this pointer.
   @param templ pointer to template object.
   @param name A valid object name or NULL. A valid object name does not start
               with a numeric character, does not contain punctation characters
               or spaces, execept '-' and '_'
   @param index A uinique index or 0

   @return
   amxd_status_ok when the object is created, or another status code when
   failed creating the object
 */
amxd_status_t amxd_object_new_instance(amxd_object_t **object,
                                       amxd_object_t *templ,
                                       const char *name,
                                       uint32_t index);

/**
   @ingroup amxd_object
   @brief
   Data model object destructor function

   Frees all memory allocated for an object.

   If the object was in a data model tree, it is removed from that tree.

   If the object has childeren (or instances) all these are freed and removed
   as well.

   @param object pointer to an object pointer.
 */
void amxd_object_delete(amxd_object_t **object);

void amxd_object_destroy(amxd_object_t **object);

static inline
amxc_llist_it_t *amxd_object_first_function(const amxd_object_t * const object) {
    return object == NULL ? NULL : amxc_llist_get_first(&object->functions);
}

static inline
amxc_llist_it_t *amxd_object_first_parameter(const amxd_object_t * const object) {
    return object == NULL ? NULL : amxc_llist_get_first(&object->parameters);
}

/**
   @ingroup amxd_object
   @brief
   Get the name of the object (or index as a string for instance objects)

   Depending on the flags given the name or index is returned for instance
   objects, for all other types of objects the flags are ignored

   @param object the object pointer
   @param flags can be one of @ref AMXD_OBJECT_NAMED or @ref AMXD_OBJECT_INDEXED

   @return
   Returns the name of the object or NULL.
 */
const char *amxd_object_get_name(const amxd_object_t * const object,
                                 const uint32_t flags);

/**
   @ingroup amxd_object
   @brief
   Get the index of an instance object

   This function returns the index of an instance object.
   For singletons or template objects this function will always return 0.

   @param object the object pointer

   @return
   Returns the index of an instance object or 0.
 */
uint32_t amxd_object_get_index(const amxd_object_t * const object);

/**
   @ingroup amxd_object
   @brief
   Returns the object type

   The type of a data model object can be:
   - amxd_object_root: The root of the data model.
     (only one of this type in the data model tree)
   - @ref amxd_object_singleton
   - @ref amxd_object_template
   - @ref amxd_object_instance
   - amxd_object_mib: a mib object can not be in the data model hierarchy
                           is only used to extend objects

   @param object the object pointer

   @return
   Returns the object type.
 */
static inline
amxd_object_type_t amxd_object_get_type(const amxd_object_t * const object) {
    return object == NULL ? amxd_object_invalid : object->type;
}
/**
   @ingroup amxd_object
   @brief
   Enable or disable an object attribute

   Disables or enables an attribute.

   The following attributes can be set - unset:
   - @ref amxd_oattr_read_only
   - @ref amxd_oattr_persistent
   - @ref amxd_oattr_private
   - @ref amxd_oattr_locked

   @note
   - Attributes of a locked object can not be changed
   - It is not possible to add functions to a locked object

   @param object the object pointer
   @param attr the object attribute id
   @param enable when true, enables the attribute, when false disables it

   @return
   Returns amxd_status_ok when attributes is changed, any other when failed
 */
amxd_status_t amxd_object_set_attr(amxd_object_t * const object,
                                   const amxd_oattr_id_t attr,
                                   const bool enable);


amxd_status_t amxd_object_set_attrs(amxd_object_t * const object,
                                    const uint32_t bitmask,
                                    bool enable);

uint32_t amxd_object_get_attrs(const amxd_object_t * const object);

/**
   @ingroup amxd_object
   @brief
   Checks if attribute is set

   The following attribute identifiers can be checked
   - @ref amxd_oattr_read_only
   - @ref amxd_oattr_persistent
   - @ref amxd_oattr_private
   - @ref amxd_oattr_locked

   @note
   - Attributes of a locked object can not be changed
   - It is not possible to add functions to a locked object

   @param object the object pointer
   @param attr the object attribute id

   @return
   Returns true if attribute is set and false when unset
 */
bool amxd_object_is_attr_set(const amxd_object_t * const object,
                             const amxd_oattr_id_t attr);

void amxd_object_send_signal(const amxd_object_t * const object,
                             const char *name,
                             amxc_var_t * const data,
                             bool trigger);

AMXD_INLINE
void amxd_object_emit_signal(const amxd_object_t * const object,
                             const char *name,
                             amxc_var_t * const data) {
    amxd_object_send_signal(object, name, data, false);
}

AMXD_INLINE
void amxd_object_trigger_signal(const amxd_object_t * const object,
                                const char *name,
                                amxc_var_t * const data) {
    amxd_object_send_signal(object, name, data, true);
}

void amxd_object_send_add_inst(amxd_object_t *instance, bool trigger);

AMXD_INLINE
void amxd_object_emit_add_inst(amxd_object_t *instance) {
    amxd_object_send_add_inst(instance, false);
}

AMXD_INLINE
void amxd_object_trigger_add_inst(amxd_object_t *instance) {
    amxd_object_send_add_inst(instance, true);
}

void amxd_object_send_del_inst(amxd_object_t *instance, bool trigger);

AMXD_INLINE
void amxd_object_emit_del_inst(amxd_object_t *instance) {
    amxd_object_send_del_inst(instance, false);
}

AMXD_INLINE
void amxd_object_trigger_del_inst(amxd_object_t *instance) {
    amxd_object_send_del_inst(instance, true);
}

void amxd_object_send_changed(amxd_object_t *object,
                              amxc_var_t *params,
                              bool trigger);

AMXD_INLINE
void amxd_object_emit_changed(amxd_object_t *object,
                              amxc_var_t *params) {
    amxd_object_send_changed(object, params, false);
}

AMXD_INLINE
void amxd_object_trigger_changed(amxd_object_t *object,
                                 amxc_var_t *params) {
    amxd_object_send_changed(object, params, true);
}

bool amxd_object_has_mib(amxd_object_t *object,
                         const char *mib_name);

amxd_status_t amxd_object_add_mib(amxd_object_t * const object,
                                  const char *mib_name);

amxd_status_t amxd_object_remove_mib(amxd_object_t * const object,
                                     const char *mib_name);

amxd_status_t amxd_object_validate(amxd_object_t * const object,
                                   int32_t depth);

amxd_status_t amxd_object_set_counter(amxd_object_t * const object,
                                      const char *name);

amxd_status_t amxd_object_list(amxd_object_t * const object,
                               bool include_priv,
                               amxc_var_t * const list);

amxd_status_t amxd_object_describe(amxd_object_t * const param,
                                   amxc_var_t * const value);

#ifdef __cplusplus
}
#endif

#endif // __AMXD_OBJECT_H__

