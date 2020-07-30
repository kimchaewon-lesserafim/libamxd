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

#define _GNU_SOURCE
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_slot.h>

#include <amxd/amxd_types.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_dm.h>

#include "amxd_priv.h"
#include "amxd_dm_priv.h"
#include "amxd_object_priv.h"
#include "amxd_assert.h"

static bool amxd_template_has_instance(const amxd_object_t * const templ,
                                       const char *name) {
    bool retval = false;

    amxc_llist_for_each(it, (&templ->instances)) {
        const char *n = NULL;
        amxd_object_t *result = amxc_llist_it_get_data(it, amxd_object_t, it);
        n = amxd_object_get_name(result, AMXD_OBJECT_NAMED);
        if(strcmp(n, name) == 0) {
            retval = true;
            break;
        }
    }

    return retval;
}

static bool amxd_template_has_index(const amxd_object_t * const templ,
                                    uint32_t index) {
    bool retval = false;
    when_true(index == 0, exit);

    amxc_llist_for_each(it, (&templ->instances)) {
        amxd_object_t *result = amxc_llist_it_get_data(it, amxd_object_t, it);
        if(result->index == index) {
            retval = true;
            break;
        }
    }

exit:
    return retval;
}

static void amxd_object_set_attributes(amxd_object_t * const object,
                                       const uint32_t attr) {
    object->attr.read_only = (attr & (1 << amxd_oattr_read_only)) == 0 ? 0 : 1;
    object->attr.persistent = (attr & (1 << amxd_oattr_persistent)) == 0 ? 0 : 1;
    object->attr.priv = (attr & (1 << amxd_oattr_private)) == 0 ? 0 : 1;
    object->attr.locked = (attr & (1 << amxd_oattr_locked)) == 0 ? 0 : 1;
}

static amxd_status_t amxd_object_instance_validate_id(amxd_object_t *templ,
                                                      const char *name,
                                                      uint32_t index) {
    amxd_status_t retval = amxd_status_ok;
    if((name != NULL) && (name[0] != 0)) {
        when_true_status(!amxd_name_is_valid(name),
                         exit,
                         retval = amxd_status_invalid_name);
        when_true_status(amxd_template_has_instance(templ, name),
                         exit,
                         retval = amxd_status_duplicate);
    }
    if(index != 0) {
        when_true_status(amxd_template_has_index(templ, index),
                         exit,
                         retval = amxd_status_duplicate);
    }

exit:
    return retval;
}

static amxd_status_t amxd_object_instance_set_index_name(amxd_object_t *object,
                                                         amxd_object_t *templ,
                                                         const char *name,
                                                         uint32_t index) {
    int retval = amxd_status_unknown_error;

    object->index = index == 0 ? templ->last_index + 1 : index;

    int size_needed = snprintf(NULL, 0, "%" PRId32, object->index);
    object->index_name = calloc(size_needed + 1, sizeof(char));
    when_null(object->index_name, exit);
    snprintf(object->index_name, size_needed + 1, "%" PRId32, object->index);
    if((name == NULL) || (name[0] == 0)) {
        object->name = strdup(object->index_name);
        when_null(object->name, exit);
    }

    if(object->index > templ->last_index) {
        templ->last_index = object->index;
    }

    retval = amxd_status_ok;

exit:
    return retval;
}

static bool amxd_object_type_is_valid(const amxd_object_type_t type) {
    return (type == amxd_object_singleton ||
            type == amxd_object_template ||
            type == amxd_object_mib);
}

static bool amxd_is_valid_counter(amxd_object_t * const counter,
                                  amxd_object_t * const counted) {
    bool retval = false;

    when_null(counter, exit);
    when_null(counted, exit);

    when_true(amxd_object_get_type(counted) != amxd_object_template, exit);

    retval = true;

exit:
    return retval;
}

static amxd_param_t *amxd_create_counter_param(amxd_object_t * const counter,
                                               amxd_object_t * const counted,
                                               const char *name) {
    amxd_param_t *param = NULL;
    amxc_var_t count;
    amxd_status_t status = amxd_status_ok;
    amxd_dm_t *dm = amxd_object_get_dm(counter);

    amxc_var_init(&count);
    when_str_empty(name, exit);
    param = amxd_object_get_param_def(counter, name);
    if(param != NULL) {
        if(!amxd_param_is_attr_set(param, amxd_pattr_counter)) {
            param = NULL;
            goto exit;
        }
    } else {
        amxd_param_new(&param, name, AMXC_VAR_ID_UINT32);
        status = amxd_object_add_param(counter, param);
        when_failed(status, exit);
        param->priv = amxd_object_get_rel_path(counted, counter, AMXD_OBJECT_NAMED);
    }

    when_null(param, exit);
    amxd_param_set_attr(param, amxd_pattr_read_only, true);
    amxd_param_set_attr(param, amxd_pattr_counter, true);

    amxc_var_set(uint32_t, &count, amxd_object_get_instance_count(counted));
    status = amxd_param_set_value(param, &count);
    when_failed(status, exit);

    amxd_param_add_action_cb(param,
                             action_param_destroy,
                             amxd_param_counter_destoy,
                             dm);

    status = amxd_status_ok;

exit:
    if(status != amxd_status_ok) {
        amxd_param_free(&param);
        param = NULL;
    }
    amxc_var_clean(&count);
    return param;
}

void amxd_object_free(amxd_object_t **object) {
    when_null(object, exit);
    when_null((*object), exit);

    amxd_object_clean((*object));

    if(amxc_llist_is_empty(&(*object)->derived_objects)) {
        free((*object));
    }

    *object = NULL;

exit:
    return;
}

amxd_status_t amxd_object_new(amxd_object_t **object,
                              const amxd_object_type_t type,
                              const char *name) {
    amxd_status_t retval = amxd_status_unknown_error;
    when_null(object, exit);
    when_true_status(!amxd_object_type_is_valid(type),
                     exit,
                     retval = amxd_status_invalid_type);
    when_true_status(!amxd_name_is_valid(name),
                     exit,
                     retval = amxd_status_invalid_name);

    *object = calloc(1, sizeof(amxd_object_t));
    when_null((*object), exit);

    retval = amxd_object_init(*object, type, name);
    when_failed(retval, exit);

exit:
    return retval;
}

amxd_status_t amxd_object_new_instance(amxd_object_t **object,
                                       amxd_object_t *templ,
                                       const char *name,
                                       uint32_t index) {
    amxd_status_t retval = amxd_status_unknown_error;
    when_null(object, exit);
    when_null(templ, exit);
    when_true_status(templ->type != amxd_object_template,
                     exit,
                     retval = amxd_status_invalid_type);
    *object = NULL;
    retval = amxd_object_instance_validate_id(templ, name, index);
    when_true(retval != amxd_status_ok, exit);
    retval = amxd_status_unknown_error;

    *object = calloc(1, sizeof(amxd_object_t));
    when_null((*object), exit);
    retval = amxd_object_init(*object, amxd_object_instance, name);
    when_true(retval != amxd_status_ok, exit);
    retval = amxd_object_instance_set_index_name((*object), templ, name, index);
    when_true(retval != amxd_status_ok, exit);

    amxc_llist_append(&templ->instances, &(*object)->it);
    retval = amxd_object_copy_children((*object), templ);
    when_failed(retval, exit);
    retval = amxd_object_copy_params((*object), templ);
    when_failed(retval, exit);
    retval = amxd_object_copy_mib_names((*object), templ);
    when_failed(retval, exit);

exit:
    if((object != NULL) && (*object != NULL)) {
        if(retval != amxd_status_ok) {
            amxd_object_clean(*object);
            free(*object);
            *object = NULL;
        }
    }
    return retval;
}

amxd_status_t amxd_object_add_object(amxd_object_t * const parent,
                                     amxd_object_t * const child) {
    amxd_status_t retval = amxd_status_unknown_error;

    when_null(parent, exit);
    when_null(child, exit);
    when_true(parent == child, exit);

    when_true_status(child->it.llist == &parent->objects,
                     exit,
                     retval = amxd_status_ok);
    when_not_null(child->it.llist, exit);

    when_true_status(!amxd_object_type_is_valid(child->type),
                     exit,
                     retval = amxd_status_invalid_type);
    when_true_status(child->type == amxd_object_mib,
                     exit,
                     retval = amxd_status_invalid_type);
    when_not_null_status(amxd_object_get_child(parent, child->name),
                         exit,
                         retval = amxd_status_duplicate);

    when_failed(amxc_llist_append(&parent->objects, &child->it), exit);
    amxd_dm_event("dm:object-added", child, NULL, false);

    retval = amxd_status_ok;

exit:
    return retval;
}

const char *amxd_object_get_name(const amxd_object_t * const object,
                                 const uint32_t flags) {
    const char *name = NULL;

    when_null(object, exit);
    if(object->type == amxd_object_instance) {
        if((flags & AMXD_OBJECT_INDEXED) == AMXD_OBJECT_INDEXED) {
            name = object->index_name;
        } else {
            name = object->name;
        }
    } else {
        name = object->name;
        if((name == NULL) && (object->derived_from.llist != NULL)) {
            amxd_object_t *super = amxd_container_of(object->derived_from.llist,
                                                     amxd_object_t,
                                                     derived_objects);

            name = amxd_object_get_name(super, AMXD_OBJECT_NAMED);
        }
    }

exit:
    return name;
}

uint32_t amxd_object_get_index(const amxd_object_t * const object) {
    return object == NULL ? 0 : object->index;
}

amxd_status_t amxd_object_set_attr(amxd_object_t * const object,
                                   const amxd_oattr_id_t attr,
                                   const bool enable) {
    amxd_status_t retval = amxd_status_unknown_error;
    uint32_t flags = 0;
    when_null(object, exit);

    when_true_status(object->type == amxd_object_mib,
                     exit,
                     retval = amxd_status_invalid_type);

    when_true_status(attr < 0 || attr > amxd_oattr_max,
                     exit,
                     retval = amxd_status_invalid_attr);

    when_true(amxd_object_is_attr_set(object, amxd_oattr_locked), exit);

    flags = amxd_object_get_attrs(object);

    if(enable) {
        flags |= amxd_bit_map(attr);
    } else {
        flags &= ~amxd_bit_map(attr);
    }

    amxd_object_set_attributes(object, flags);
    retval = amxd_status_ok;

exit:
    return retval;
}

amxd_status_t amxd_object_set_attrs(amxd_object_t * const object,
                                    const uint32_t bitmask,
                                    bool enable) {
    amxd_status_t retval = amxd_status_unknown_error;
    uint32_t flags = 0;
    uint32_t all = 0;

    when_null(object, exit);
    when_true_status(object->type == amxd_object_mib,
                     exit,
                     retval = amxd_status_invalid_type);

    for(int i = 0; i <= amxd_oattr_max; i++) {
        all |= amxd_bit_map(i);
    }

    when_true_status(bitmask > all, exit, retval = amxd_status_invalid_attr);

    flags = amxd_object_get_attrs(object);

    if(enable) {
        flags |= bitmask;
    } else {
        flags &= ~bitmask;
    }

    amxd_object_set_attributes(object, flags);
    retval = amxd_status_ok;

exit:
    return retval;
}

uint32_t amxd_object_get_attrs(const amxd_object_t * const object) {
    uint32_t attributes = 0;
    when_null(object, exit);

    attributes |= object->attr.read_only << amxd_oattr_read_only;
    attributes |= object->attr.persistent << amxd_oattr_persistent;
    attributes |= object->attr.priv << amxd_oattr_private;
    attributes |= object->attr.locked << amxd_oattr_locked;

exit:
    return attributes;
}

bool amxd_object_is_attr_set(const amxd_object_t * const object,
                             const amxd_oattr_id_t attr) {
    uint32_t flags = 0;
    bool retval = false;
    when_null(object, exit);
    when_true(attr < 0 || attr > amxd_oattr_max, exit);

    flags = amxd_object_get_attrs(object);
    retval = (flags & (1 << attr)) != 0 ? true : false;

exit:
    return retval;
}

amxd_status_t amxd_object_set_counter(amxd_object_t * const object,
                                      const char *name) {
    amxd_status_t status = amxd_status_unknown_error;
    amxd_dm_t *dm = NULL;
    char *path = NULL;
    amxd_param_t *param = NULL;
    amxc_string_t expression;
    amxd_object_t *container = NULL;

    amxc_string_init(&expression, 0);

    container = amxd_object_get_parent(object);
    while(container &&
          amxd_object_get_type(container) != amxd_object_singleton) {
        container = amxd_object_get_parent(container);
    }
    when_true(!amxd_is_valid_counter(container, object), exit);
    param = amxd_create_counter_param(container, object, name);
    when_null(param, exit);

    dm = amxd_object_get_dm(container);
    when_null(dm, exit);
    path = amxd_object_get_path(object, AMXD_OBJECT_NAMED);
    amxc_string_appendf(&expression, "object == \"%s\"", path);
    amxp_slot_connect(&dm->sigmngr, "dm:instance-added", amxc_string_get(&expression, 0), amxd_param_counter_slot, param);
    amxp_slot_connect(&dm->sigmngr, "dm:instance-removed", amxc_string_get(&expression, 0), amxd_param_counter_slot, param);
    amxp_slot_connect(&dm->sigmngr, "dm:object-removed", amxc_string_get(&expression, 0), amxd_param_counter_slot, param);
    amxp_slot_connect(&dm->sigmngr, "app:start", amxc_string_get(&expression, 0), amxd_param_counter_slot, param);

    status = amxd_status_ok;

exit:
    if(status != amxd_status_ok) {
        amxd_param_free(&param);
    }
    free(path);
    amxc_string_clean(&expression);
    return status;
}