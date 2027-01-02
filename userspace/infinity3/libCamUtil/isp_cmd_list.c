#include "camlog.h"
#include "isp_cmd_list.h"
#include "isp_sys_api.h"

cmd_list_handle g_scl_ve_cmd_list = {
	.cmd_list = LIST_HEAD_INIT(g_scl_ve_cmd_list.cmd_list),
	.lock = PTHREAD_MUTEX_INITIALIZER,
};

cmd_list_handle *GET_SCL_VE_CMD_LIST(void)
{
	return &g_scl_ve_cmd_list;
}

CmdReqStatus cmd_list_put(struct list_head *cmd_list, u64 FID, CmdReqCB cb, void *data)
{
	CmdReq *req = IspSysMalloc(sizeof(*req));

	if (!req)
		return CMD_OUT_OF_MEM;
	req->FrameID = FID;
	req->cb = cb;
	req->data = data;
	list_add_tail(&req->entry, cmd_list);
	return CMD_REQ_WAIT;
}

void cmd_list_proc(struct list_head *cmd_list)
{
	struct list_head *iter, *tmp;

	list_for_each_safe(iter, tmp, cmd_list) {
		CmdReq *cmd = list_entry(iter, CmdReq, entry);

		if (get_global_fcount() == cmd->FrameID) {
			cmd->cb(CMD_REQ_TRIGGER, cmd->data);
			list_del(iter);
			IspSysFree(cmd);
		} else if (get_global_fcount() > cmd->FrameID) {
			cmd->cb(CMD_REQ_EXPIRED, cmd->data);
			list_del(iter);
			IspSysFree(cmd);
		}
	}
}

void cmd_list_free(struct list_head *cmd_list)
{
	struct list_head *iter, *tmp;

	list_for_each_safe(iter, tmp, cmd_list) {
		list_del(iter);
		IspSysFree(list_entry(iter, CmdReq, entry));
	}
}

CmdReqStatus cmd_list_put_safe(cmd_list_handle *handle, u64 FID, CmdReqCB cb, void *data)
{
	CmdReq *req = IspSysMalloc(sizeof(*req));

	if (!req)
		return CMD_OUT_OF_MEM;
	req->FrameID = FID;
	req->cb = cb;
	req->data = data;
	pthread_mutex_lock(&handle->lock);
	list_add_tail(&req->entry, &handle->cmd_list);
	handle->n_elm++;
	pthread_mutex_unlock(&handle->lock);
	return CMD_REQ_WAIT;
}

void cmd_list_proc_safe(cmd_list_handle *handle)
{
	struct list_head *iter, *tmp;

	pthread_mutex_lock(&handle->lock);
	list_for_each_safe(iter, tmp, &handle->cmd_list) {
		CmdReq *cmd = list_entry(iter, CmdReq, entry);

		if (get_global_fcount() == cmd->FrameID) {
			int ret;

			pthread_mutex_unlock(&handle->lock);
			ret = cmd->cb(CMD_REQ_TRIGGER, cmd->data);
			pthread_mutex_lock(&handle->lock);
			if (ret != CMD_REQ_RETRY) {
				list_del(iter);
				IspSysFree(cmd);
				handle->n_elm--;
			}
		} else if (get_global_fcount() > cmd->FrameID) {
			int ret;

			pthread_mutex_unlock(&handle->lock);
			ret = cmd->cb(CMD_REQ_EXPIRED, cmd->data);
			pthread_mutex_lock(&handle->lock);
			if (ret != CMD_REQ_RETRY) {
				list_del(iter);
				IspSysFree(cmd);
				handle->n_elm--;
			}
		}
	}
	pthread_mutex_unlock(&handle->lock);
}

unsigned int cmd_list_size_safe(cmd_list_handle *handle)
{
	return handle->n_elm;
}

void cmd_list_free_safe(cmd_list_handle *handle)
{
	struct list_head *iter, *tmp;

	pthread_mutex_lock(&handle->lock);
	list_for_each_safe(iter, tmp, &handle->cmd_list) {
		CmdReq *cmd = list_entry(iter, CmdReq, entry);

		list_del(iter);
		IspSysFree(cmd);
	}
	pthread_mutex_unlock(&handle->lock);
}

void cmd_list_free_all(void)
{
	cmd_list_free_safe(GET_SCL_VE_CMD_LIST());
}
