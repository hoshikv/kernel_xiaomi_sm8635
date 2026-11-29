#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/err.h>
#include <linux/proc_fs.h>
#include <linux/version.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/sched.h>
#include <linux/printk.h>
#include <linux/sched/signal.h>
#include <linux/rculist.h>
#include <linux/oplus_freeze.h>

#define SYSTEM_SERVER_PROCESS		"system_server"
#define KHUNG_TASK_PROCESS		"khungtaskd"

#define OPLUS_FREEZE_DIR		"oplus_freeze_process"
#define SYSTEM_SERVER_ORDER_ADV_ENABLE	"ss_order_adv_enable"

static struct proc_dir_entry *oplus_freeze_proc;
static struct proc_dir_entry *oplus_freeze_hook_on_proc;
static bool ss_order_adv_enable = true;

void oplus_freeze_advance_system_server(void)
{
	struct task_struct *g;
	struct task_struct *pos = NULL, *ss = NULL;
	unsigned long irqflags;

	if (!READ_ONCE(ss_order_adv_enable))
		return;

	write_lock_irqsave(&tasklist_lock, irqflags);
	for_each_process(g) {
		if (!pos && !strncmp(g->comm, KHUNG_TASK_PROCESS, TASK_COMM_LEN))
			pos = g;
		if (!ss && !strncmp(g->comm, SYSTEM_SERVER_PROCESS, TASK_COMM_LEN))
			ss = g;
		if (pos && ss)
			break;
	}

	if (pos && ss && pos != ss && ss->tasks.prev != &pos->tasks) {
		list_del_rcu(&ss->tasks);
		list_add_rcu(&ss->tasks, &pos->tasks);
	}
	write_unlock_irqrestore(&tasklist_lock, irqflags);
}

static ssize_t oplus_freeze_hook_write(struct file *file,
		const char __user *buff, size_t len, loff_t *data)
{
	char buf[10] = {0};
	unsigned int val = 0;

	if (len >= sizeof(buf))
		return -EINVAL;

	if (copy_from_user(buf, buff, len))
		return -EFAULT;

	if (kstrtouint(buf, 10, &val))
		return -EINVAL;

	WRITE_ONCE(ss_order_adv_enable, !!val);
	return len;
}

static int oplus_freeze_hook_show(struct seq_file *seq, void *v)
{
	seq_printf(seq, "%d\n", READ_ONCE(ss_order_adv_enable));
	return 0;
}

static int oplus_freeze_hook_open(struct inode *inode, struct file *file)
{
	return single_open(file, oplus_freeze_hook_show, NULL);
}

static const struct proc_ops oplus_freeze_hook_fops = {
	.proc_open	= oplus_freeze_hook_open,
	.proc_write	= oplus_freeze_hook_write,
	.proc_read	= seq_read,
	.proc_lseek	= default_llseek,
	.proc_release	= seq_release,
};

static int __init freeze_process_hook_init(void)
{
	oplus_freeze_proc = proc_mkdir(OPLUS_FREEZE_DIR, NULL);
	if (!oplus_freeze_proc)
		return -ENOMEM;

	oplus_freeze_hook_on_proc = proc_create(SYSTEM_SERVER_ORDER_ADV_ENABLE,
						0664, oplus_freeze_proc,
						&oplus_freeze_hook_fops);
	if (!oplus_freeze_hook_on_proc) {
		remove_proc_entry(OPLUS_FREEZE_DIR, NULL);
		oplus_freeze_proc = NULL;
		return -ENOMEM;
	}

	pr_info("[freeze_process_hook] built-in init ok\n");
	return 0;
}
late_initcall(freeze_process_hook_init);
