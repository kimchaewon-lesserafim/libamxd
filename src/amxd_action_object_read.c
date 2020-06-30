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

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>

#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_object.h>

#include "amxd_priv.h"
#include "amxd_assert.h"

static void amxd_get_values_add_parameters(amxd_object_t * const object,
                                           bool include_priv,
                                           amxc_var_t * const retval) {
    amxc_llist_for_each(it, (&object->parameters)) {
        amxd_param_t *param = amxc_llist_it_get_data(it, amxd_param_t, it);
        const char *name = amxd_param_get_name(param);
        amxc_var_t *value = NULL;
        if(!amxd_can_add_parameter(object, param, include_priv)) {
            continue;
        }
        value = amxc_var_add_new_key(retval, name);
        amxd_param_get_value(param, value);
    }
}

static amxd_status_t amxd_get_f_values_add_parameters(amxd_object_t * const object,
                                                      bool include_priv,
                                                      const amxc_llist_t *params,
                                                      amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_llist_for_each(it, params) {
        amxd_param_t *param = NULL;
        amxc_var_t *value = NULL;
        amxc_var_t *param_name = amxc_var_from_llist_it(it);
        const char *name = amxc_var_constcast(cstring_t, param_name);
        when_null_status(name,
                         exit,
                         status = amxd_status_invalid_function_argument);
        param = amxd_object_get_param_def(object, name);
        when_null_status(param,
                         exit,
                         status = amxd_status_parameter_not_found);
        if(!amxd_can_add_parameter(object, param, include_priv)) {
            continue;
        }
        value = amxc_var_add_new_key(retval, name);
        amxd_param_get_value(param, value);
    }
    status = amxd_status_ok;

exit:
    return status;
}

static amxd_status_t amxd_action_get_values(amxd_object_t * const object,
                                            bool include_priv,
                                            amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_set_type(retval, AMXC_VAR_ID_HTABLE);
    if(amxd_object_get_type(object) == amxd_object_template) {
        amxd_get_values_add_parameters(object, include_priv, retval);
        amxc_llist_for_each(it, (&object->instances)) {
            amxd_object_t *obj = amxc_llist_it_get_data(it, amxd_object_t, it);
            const char *name = amxd_object_get_name(obj, AMXD_OBJECT_NAMED);
            amxc_var_t *inst = amxc_var_add_new_key(retval, name);
            status = amxd_action_get_values(obj, include_priv, inst);
            when_failed(status, exit);
        }
    } else {
        amxd_get_values_add_parameters(object, include_priv, retval);
    }

    status = amxd_status_ok;

exit:
    return status;
}

static amxd_status_t amxd_action_get_filter_values(amxd_object_t * const object,
                                                   bool include_priv,
                                                   const amxc_llist_t *params,
                                                   amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_set_type(retval, AMXC_VAR_ID_HTABLE);
    if(amxd_object_get_type(object) == amxd_object_template) {
        status = amxd_get_f_values_add_parameters(object,
                                                  include_priv,
                                                  params,
                                                  retval);
        when_failed(status, exit);
        amxc_llist_for_each(it, (&object->instances)) {
            amxd_object_t *obj = amxc_llist_it_get_data(it, amxd_object_t, it);
            const char *name = amxd_object_get_name(obj, AMXD_OBJECT_NAMED);
            amxc_var_t *inst = amxc_var_add_new_key(retval, name);
            status = amxd_action_get_filter_values(obj, include_priv, params, inst);
            if(status == amxd_status_parameter_not_found) {
                continue;
            }
            when_failed(status, exit);
        }
    } else {
        status = amxd_get_f_values_add_parameters(object,
                                                  include_priv,
                                                  params,
                                                  retval);
        when_failed(status, exit);
    }

    status = amxd_status_ok;
exit:
    return status;
}

bool AMXD_PRIVATE amxd_can_add_parameter(const amxd_object_t * const object,
                                         const amxd_param_t * const param,
                                         bool include_priv) {
    bool retval = true;
    if(amxd_param_is_attr_set(param, amxd_pattr_private) &&
       !include_priv) {
        retval = false;
        goto exit;
    }
    if((object->type == amxd_object_instance) &&
       !amxd_param_is_attr_set(param, amxd_pattr_instance)) {
        retval = false;
        goto exit;
    }
    if((object->type == amxd_object_template) &&
       !amxd_param_is_attr_set(param, amxd_pattr_template)) {
        retval = false;
        goto exit;
    }
exit:
    return retval;
}

amxd_status_t amxd_action_object_read(amxd_object_t * const object,
                                      AMXD_UNUSED amxd_param_t * const p,
                                      amxd_action_t reason,
                                      const amxc_var_t * const args,
                                      amxc_var_t * const retval,
                                      AMXD_UNUSED void *priv) {
    amxd_status_t status = amxd_status_unknown_error;
    const amxc_llist_t *params = NULL;
    bool include_priv = false;
    amxc_var_t *temp = NULL;

    when_null(object, exit);
    when_null(retval, exit);
    when_true_status(reason != action_object_read,
                     exit,
                     status = amxd_status_function_not_implemented);

    when_true_status(!amxc_var_is_null(args) &&
                     amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE,
                     exit,
                     status = amxd_status_invalid_function_argument);

    temp = amxc_var_get_key(args, "parameters", AMXC_VAR_FLAG_DEFAULT);
    when_true_status(!amxc_var_is_null(temp) &&
                     amxc_var_type_of(temp) != AMXC_VAR_ID_LIST,
                     exit,
                     status = amxd_status_invalid_function_argument);
    params = amxc_var_is_null(temp) ? NULL : amxc_var_constcast(amxc_llist_t, temp);
    temp = amxc_var_get_key(args, "include_priv", AMXC_VAR_FLAG_DEFAULT);
    include_priv = amxc_var_is_null(temp) ? false : amxc_var_dyncast(bool, temp);

    if(params != NULL) {
        status = amxd_action_get_filter_values(object, include_priv, params, retval);
    } else {
        status = amxd_action_get_values(object, include_priv, retval);
    }

exit:
    if(status != amxd_status_ok) {
        amxc_var_clean(retval);
    }
    return status;
}

amxd_status_t amxd_object_get_params(amxd_object_t * const object,
                                     bool include_priv,
                                     amxc_var_t * const params) {
    amxd_status_t retval = amxd_status_unknown_error;
    amxc_var_t args;

    amxc_var_init(&args);
    when_null(object, exit);
    when_null(params, exit);

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(bool, &args, "include_priv", include_priv);
    retval = amxd_dm_invoke_action(object,
                                   NULL,
                                   action_object_read,
                                   &args,
                                   params);

exit:
    amxc_var_clean(&args);
    return retval;
}