/* motd_main SUPPORT (macmotd) */
/* charset=ISO8859-1 */
/* lang=C++20 */

/* small Message-Of-The-Day (MOTD) server for macOS */
/* version %I% last-modified %G% */

#define	CF_DEBUG	0		/* debugging */

/* revision history:

	= 1989-03-01, David A-D- Morano
	This subroutine was originally written.

*/

/* Copyright © 1989 David A­D­ Morano.  All rights reserved. */

/*******************************************************************************

	Name:
	main

	Description:
	This is a small Message-Of-The-Day (MOTD) server for macOS.

	Synopsis:
	$ macmotd [<file>]

	Arguments:
	<file>		optional MOTD file to write

	Returns:
	==0		for normal operation success
	!=0		some error

*******************************************************************************/

#include	<envstandards.h>	/* ordered first to configure */
#include	<sys/param.h>		/* POSIX® |MAXPATHLEN| */
#include	<unistd.h>		/* POSIX® */
#include	<fcntl.h>		/* POSIX® */
#include	<ctime>			/* CSTD */
#include	<cstddef>		/* CSTD */
#include	<cstdlib>		/* CSTD */
#include	<new>			/* C++STD */
#include	<utility>		/* C++STD */
#include	<fstream>		/* C++STD */
#include	<clanguage.h>		/* LIBU */
#include	<usysbase.h>		/* LIBU */
#include	<usyscalls.h>		/* LIBU */
#include	<mapex.h>		/* LIBU */
#include	<localmisc.h>		/* LIBU */
#include	<dprint.hh>		/* LIBU |DPRINTF(3u)| */

#pragma		GCC dependency		"mod/libutil.ccm"

import libutil ;			/* |lenstr(3u)| + |getlenstr(3u)| */
import ureserve ;			/* |sfx(3u)| */

/* local defines */

#define	INTRUN		(30*60)		/* seconds */
#define	INTUPDATE	9		/* seconds */

#define	FN_MOTD		"/etc/motd"

#ifndef	CF_DEBUG
#define	CF_DEBUG	0		/* debugging */
#endif


/* imported namespaces */

using libu::uloadavgd ;			/* subroutine (libu) */
using libu::ustrftime ;			/* subroutine (libu) */
using libu::snprintf ;			/* subroutine (libu) */
using libu::snloadavgd ;		/* subroutine (libu) */
using libu::snwcpy ;			/* subroutine (libu) */
using libu::siochr ;			/* subroutine (libu) */
using libu::rmrchr ;			/* subroutine (libu) */


/* local typedefs */


/* external subroutines */


/* external variables */


/* local structures */

namespace {
    enum proginfomems {
	proginfomem_start,
	proginfomem_finish,
	proginfomem_servbeg,
	proginfomem_servend,
	proginfomem_overlast
    } ; /* end enum */
    struct proginfo ;
    struct proginfo_co {
	proginfo	*op = nullptr ;
	int		w = -1 ;
	void operator () (proginfo *p,int m) noex {
	    op = p ;
	    w = m ;
	} ; /* end */
	int operator () (int = 0) noex ;
	operator int	() noex {
	    return operator () (0) ;
	} ; /* end */
    } ; /* end struct (proginfo_co) */
    struct proginfo {
	friend		proginfo_co ;
	proginfo_co	start ;
	proginfo_co	finish ;
	proginfo_co	servbeg ;
	proginfo_co	servend ;
	mainv		argv ;
	mainv		envv ;
	cchar		*pn = nullptr ;
	cchar		*fn = FN_MOTD ;
	char		*lbuf = nullptr ;
	int		argc ;
	int		pm = 0 ;
	int		llen = 0 ;
	proginfo(int c,mainv a,mainv e) noex : argc(c), argv(a), envv(e) { 
	    start	(this,proginfomem_start) ;
	    finish	(this,proginfomem_finish) ;
	    servbeg	(this,proginfomem_servbeg) ;
	    servend	(this,proginfomem_servend) ;
	} ; /* end */
	proginfo() noex : proginfo(0,nullptr,nullptr) { } ;
	void operator () (int c,mainv a,mainv e) noex {
	    argc = c ;
	    argv = a ;
	    envv = e ;
	} ; /* end */
	int proc	() noex ;
	int proc_pmbeg	() noex ;
	int proc_pmend	() noex ;
	int procfile	(time_t) noex ;
	int procln	(time_t) noex ;
	int procln_node	(int) noex ;
	int procln_str	(int,cchar *) noex ;
	int procln_date	(int,con tm *) noex ;
	int procln_la	(int) noex ;
	int procln_eol	(int) noex ;
    private:
	int istart	() noex ;
	int ifinish	() noex ;
	int getpn	(mainv) noex ;
	int iservbeg	() noex ;
	int iservend	() noex ;
    } ; /* end struct (proginfo) */
} /* end namespace */


/* forward references */


/* local variables */

enum progmodes {
	progmode_macmotd,
	progmode_overlast
} ; /* end enum */

constexpr cpcchar	prognames[] = {
	[progmode_macmotd]	= "macmotd",
	[progmode_overlast]	= nullptr
} ; /* end struct */

constexpr MAPEX		mapexs[] = {
	{ SR_NOENT,	EX_NOUSER	},
	{ SR_AGAIN,	EX_TEMPFAIL	},
	{ SR_DEADLK,	EX_TEMPFAIL	},
	{ SR_NOLCK,	EX_TEMPFAIL	},
	{ SR_TXTBSY,	EX_TEMPFAIL	},
	{ SR_ACCESS,	EX_NOPERM	},
	{ SR_REMOTE,	EX_PROTOCOL	},
	{ SR_NOSPC,	EX_TEMPFAIL	},
	{ SR_INTR,	EX_INTR		},
	{ SR_EXIT,	EX_TERM		},
	{ SR_NOMSG,	EX_OSERR	},
	{ SR_NOSYS,	EX_OSFILE	},
	{ 0, 0 }
} ; /* end array (mapex) */

constexpr int		maxlinelen	= MAXLINELEN ;
constexpr int		nodenamelen	= NODENAMELEN ;
constexpr int		nlas		= 3 ;	/* max fixed by convention */
constexpr bool		f_debug		= CF_DEBUG ;


/* exported variables */


/* exported subroutines */

int main(int argc,mainv argv,mainv envv) {
	int		ex = EX_OK ;
	int		rs ;
	int		rs1 ;
	DPRINTF("ent\n") ;
	if (proginfo pi(argc,argv,envv) ; (rs = pi.start) >= 0) {
	    if ((rs = pi.servbeg) >= 0) {
                switch (pi.pm) {
                case progmode_macmotd:
                    rs = pi.proc() ;
                    break ;
		default:
		    rs = SR_BUGCHECK ;
		    break ;
                } /* end switch */
		rs1 = pi.servend ;
		if (rs >= 0) rs = rs1 ;
	    } /* end if (flist-) */
	    rs1 = pi.finish ;
	    if (rs >= 0) rs = rs1 ;
	} /* end if (proginfo) */
	if ((ex == EX_OK) && (rs < 0)) {
	    ex = mapex(mapexs,rs) ;
	} /* end if (error) */
	DPRINTF("ret ex=%d rs=%d\n",ex,rs) 
	return ex ;
} /* end subroutine (main) */


/* local subroutines */

int proginfo::istart() noex {
	int		rs ;
	if ((rs = getpn(prognames)) >= 0) {
	    rs = 0 ;
	} /* end if (proginfo::getpn) */
	return rs ;
} /* end method (proginfo::istart) */

int proginfo::ifinish() noex {
	return SR_OK ;
} /* end method (proginfo::ifinish) */

int proginfo::getpn(mainv names) noex {
	int		rs = SR_FAULT ;
	DPRINTF("ent\n") ;
	if (argv) ylikely {
	    rs = SR_NOMSG ;
	    if ((argc > 0) && argv[0]) ylikely {
		cchar	*arg0 = argv[0] ;
	        cchar *bp ; 
		if (int bl ; (bl = sfbasename(arg0,-1,&bp)) > 0) {
		    if (int pl = rmrchr(bp,bl,'.') ; pl > 0) {
	                if ((pm = matstr(names,bp,pl)) >= 0) {
			    pn = names[pm] ;
		            rs = pm ;
	                } /* end if (matstr) */
		    } /* end if (non-zero positive progname) */
		} /* end if (have base-name) */
	    } /* end if (have first argument) */
	} /* end if (non-null) */
	DPRINTF("ret rs=%d\n",rs) 
	return rs ;
} /* end method (proginfo::getpn) */

int proginfo::iservbeg() noex {
    	cnullptr	np{} ;
    	cnothrow	nt{} ;
	int		rs ;
	if ((rs = maxlinelen) >= 0) ylikely {
	    cint	maxline = rs ;
	    rs = SR_NOMEM ;
	    if ((lbuf = new(nt) char[maxline + 1]) != np) ylikely {
		llen = maxline ;
		rs = SR_OK ;
	    } /* end if (new-char) */
	} /* end if (maxlinelen) */
	return rs ;
} /* end method (proginfo::iservbeg) */

int proginfo::iservend() noex {
	int		rs = SR_OK ;
	if (lbuf) ylikely {
	    delete [] lbuf ;
	    lbuf = nullptr ;
	    llen = 0 ;
	} /* end if (delete-char) */
	return rs ;
} /* end method (proginfo::iservend) */

int proginfo::proc() noex {
	custime		tistart = getustime ;
	int		rs ;
	int		rs1 ;
	int		c = 0 ;
	if ((rs = proc_pmbeg()) >= 0) {
	    ustime	ticur = tistart ;
	    cauto lamb = [this,tistart,&ticur] () noex {
		int	rsl = SR_OK ;
	        if ((ticur - tistart) < INTRUN) {
	    	    rsl = procfile(ticur) ;
		}
		return rsl ;
	    } ; /* end */
	    while ((rs = lamb()) > 0) {
		sleep(INTUPDATE) ;
		ticur = getustime ;
	    } /* end while */
	    rs1 = proc_pmend() ;
	    if (rs >= 0) rs = rs1 ;
	} /* end if (proc_pm) */
	return (rs >= 0) ? c : rs ;
} /* end subroutine (proginfo::process) */

int proginfo::procfile(time_t ti) noex {
	int		rs = SR_FAULT ;
	int		rs1 ;
	int		wlen = 0 ;
	DPRINTF("ent\n") ;
	if (fn) ylikely {
	    rs = SR_INVALID ;
	    if (fn[0]) ylikely {
		cint	of = O_WRONLY ;
		cmode	om = 0664 ;
		if ((rs = u_open(fn,of,om)) >= 0) ylikely {
	    	    cint	fd = rs ;
		    if ((rs = procln(ti)) >= 0) ylikely {
			if ((rs = u_write(fd,lbuf,rs)) >= 0) ylikely {
			    coff fo = off_t(rs) ;
			    wlen = rs ;
			    rs = u_ftruncate(fd,fo) ;
			} /* end if (u_write) */
		    } /* end if (procln) */
	    	    rs1 = u_close(fd) ;
	    	    if (rs >= 0) rs = rs1 ;
		} /* end if (file) */
	    } /* end if (valid) */
	} /* end if (non-null) */
	DPRINTF("ret rs=%d wlen=%d\n",rs,wlen) ;
	return (rs >= 0) ? wlen : rs ;
} /* end subroutine (proginfo::procfile) */

int proginfo::procln(time_t ti) noex {
	constexpr cchar	sep[] = " - " ;
	cnullptr	np{} ;
	int		rs = SR_OK ;
	int		wl = 0 ;
	DPRINTF("ent\n") ;
	if (TM ts ; localtime_r(&ti,&ts) != np) ylikely {
	    if ((rs = procln_node(wl)) >= 0) ylikely {
	        wl += rs ;
	        if ((rs = procln_str(wl,sep)) >= 0) ylikely {
	            wl += rs ;
	            if ((rs = procln_date(wl,&ts)) >= 0) ylikely {
	                wl += rs ;
	                if ((rs = procln_str(wl,sep)) >= 0) ylikely {
	                    wl += rs ;
	                    if ((rs = procln_la(wl)) >= 0) ylikely {
	                        wl += rs ;
	                        if ((rs = procln_eol(wl)) >= 0) ylikely {
	                            wl += rs ;
				}
			    }
			}
		    }
		}
	    }
	} /* end if (conversion ok) */
	DPRINTF("ret rs=%d wl=%d\n",rs,wl) ;
	return (rs >= 0) ? wl : rs ;
} /* end subroutine (proginfo::procln) */

int proginfo::procln_node(int i) noex {
    	cnothrow	nt{} ;
	int		rs ;
	DPRINTF("ent\n") ;
	if ((rs = nodenamelen) >= 0) ylikely {
	    cint	nlen = rs ;
	    rs = SR_NOMEM ;
	    if (char *nbuf = new(nt) char[nlen + 1]) ylikely {
	        if ((rs = u_getnodename(nbuf,nlen)) >= 0) ylikely {
		    cint	bl = (llen - i) ;
		    charp	bp = (lbuf + i) ;
		    int		nl = rs ;
		    if (int si ; (si = siochr(nbuf,nl,'.')) >= 0) {
			nl = si ;
		    } /* end if (siochr) */
		    rs = snwcpy(bp,bl,nbuf,nl) ;
	        } /* end if (u_getnodename) */
		delete [] nbuf ;
	    } /* end if (m-a-f) */
	} /* end if (nodenamelen) */
	DPRINTF("ret rs=%d\n",rs) 
	return rs ;
} /* end subroutine (proginfo::procln_node) */

int proginfo::procln_str(int i,cchar *s) noex {
	cint		bl = (llen - i) ;
	charp		bp = (lbuf + i) ;
	return snwcpy(bp,bl,s) ;
} /* end subroutine (proginfo::procln_str) */

int proginfo::procln_date(int i,const tm *tsp) noex {
	constexpr cchar	fmt[] = "%a %e %b %H:%M" ;
	cint		bl = (llen - i) ;
	charp		bp = (lbuf + i) ;
	return ustrftime(bp,bl,fmt,tsp) ;
} /* end subroutine (proginfo::procln_date) */

int proginfo::procln_la(int i) noex {
	cint		bl = (llen - i) ;
	int		rs ;
	charp		bp = (lbuf + i) ;
	if (double dla[nlas] ; (rs = uloadavgd(dla,nlas)) >= 0) ylikely {
	    cint	prec = 1 ;
	    rs = snloadavgd(bp,bl,prec,dla,nlas) ;
	} /* end */
	return rs ;
} /* end subroutine (proginfo::procln_la) */

int proginfo::procln_eol(int i) noex {
	cint		bl = (llen - i) ;
	int		rs = SR_OVERFLOW ;
	charp		bp = (lbuf + i) ;
	if (bl > 0) ylikely {
	    *bp++ = eol ;
	    *bp = eos ;
	    rs = 1 ;
	} /* end */
	return rs ;
} /* end subroutine (proginfo::procln_eol) */

int proginfo::proc_pmbeg() noex {
	int		rs = SR_OK ;
	if ((argc > 1) && argv[1]) ylikely {
	    fn = argv[1] ;
	} /* end */
	return rs ;
} /* end subroutine (proginfo::proc_pmbeg) */

int proginfo::proc_pmend() noex {
	return SR_OK ;
} /* end subroutine (proginfo::proc_pmend) */

int proginfo_co::operator () (int) noex {
	int		rs = SR_BUGCHECK ;
	if (op) ylikely {
	    switch (w) {
	    case proginfomem_start:
	        rs = op->istart() ;
	        break ;
	    case proginfomem_finish:
	        rs = op->ifinish() ;
	        break ;
	    case proginfomem_servbeg:
	        rs = op->iservbeg() ;
	        break ;
	    case proginfomem_servend:
	        rs = op->iservend() ;
	        break ;
	    } /* end switch */
	} /* end if (non-null) */
	return rs ;
} /* end method (proginfo_co::operator) */


