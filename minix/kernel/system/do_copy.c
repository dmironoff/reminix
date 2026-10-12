/* The kernel call implemented in this file:
 *   m_type:	SYS_VIRCOPY
 *
 * The parameters for this kernel call are:
 *   m_lsys_krn_sys_copy.src_addr		source virtual address
 *   m_lsys_krn_sys_copy.src_endpt		source process number
 *   m_lsys_krn_sys_copy.dst_addr		destination virtual address
 *   m_lsys_krn_sys_copy.dst_endpt		destination process number
 *   m_lsys_krn_sys_copy.nr_bytes		number of bytes to copy
 *   m_lsys_krn_sys_copy.flags
 *
 * Physical memory is not reachable here (NONE is not a process); it has its
 * own kernel calls, do_copy_phys.c.  SYS_PHYSCOPY has no handler any more.
 */

#include "kernel/system.h"
#include "kernel/vm.h"
#include <assert.h>

#if USE_VIRCOPY

/*===========================================================================*
 *				do_copy					     *
 *===========================================================================*/
int do_copy(struct proc * caller, message * m_ptr)
{
/* Handle sys_vircopy(): copy data between the address spaces of two
 * processes (or the kernel).
 */
  endpoint_t endpt[2];		/* source and destination process */
  vir_bytes addr[2];		/* source and destination address */
  phys_bytes bytes;		/* number of bytes to copy */
  int i;

#if 0
  if (caller->p_endpoint != PM_PROC_NR && caller->p_endpoint != VFS_PROC_NR &&
	caller->p_endpoint != RS_PROC_NR && caller->p_endpoint != MEM_PROC_NR &&
	caller->p_endpoint != VM_PROC_NR)
  {
	static int first=1;
	if (first)
	{
		first= 0;
		printf(
"do_copy: got request from %d (source %d, destination %d)\n",
			caller->p_endpoint,
			m_ptr->m_lsys_krn_sys_copy.src_endpt,
			m_ptr->m_lsys_krn_sys_copy.dst_endpt);
	}
  }
#endif

  /* Dismember the command message. */
  endpt[_SRC_] = m_ptr->m_lsys_krn_sys_copy.src_endpt;
  endpt[_DST_] = m_ptr->m_lsys_krn_sys_copy.dst_endpt;

  addr[_SRC_] = m_ptr->m_lsys_krn_sys_copy.src_addr;
  addr[_DST_] = m_ptr->m_lsys_krn_sys_copy.dst_addr;
  bytes = m_ptr->m_lsys_krn_sys_copy.nr_bytes;

  /* Now do some checks for both the source and destination process.
   * This is done once for _SRC_, then once for _DST_. 
   */
  for (i=_SRC_; i<=_DST_; i++) {
	int p;
      /* Check if process number was given implicitly with SELF and is valid. */
      if (endpt[i] == SELF)
	endpt[i] = caller->p_endpoint;
      if(! isokendpt(endpt[i], &p)) {
	printf("do_copy: %d: %d not ok endpoint\n", i, endpt[i]);
	return(EINVAL); 
      }
  }

  /* Check for overflow. This would happen for 64K segments and 16-bit 
   * vir_bytes. Especially copying by the PM on do_fork() is affected. 
   */
  if (bytes != (phys_bytes) (vir_bytes) bytes) return(E2BIG);

  /* Now try to make the actual virtual copy. */
  if(m_ptr->m_lsys_krn_sys_copy.flags & CP_FLAG_TRY) {
	int r;
	assert(caller->p_endpoint == VFS_PROC_NR);
	r = virtual_copy(endpt[_SRC_], addr[_SRC_], endpt[_DST_], addr[_DST_],
		bytes);
	if(r == EFAULT_SRC || r == EFAULT_DST) return r = EFAULT;
	return r;
  } else {
	return( virtual_copy_vmcheck(caller, endpt[_SRC_], addr[_SRC_],
		endpt[_DST_], addr[_DST_], bytes) );
  }
}
#endif /* USE_VIRCOPY */
