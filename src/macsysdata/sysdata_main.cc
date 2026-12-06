/* sysdata_main SUPPORT (macsysdata) */
/* charset=ISO8859-1 */
/* lang=C++20 */

/* print-out System-Data */
/* version %I% last-modified %G% */


/* revision history:

	= 2000-03-01, David A-D- Morano
	This subroutine was originally written.  This program is a
	hack for use on MacOS.

*/

/* Copyright © 2000 David A-D- Morano.  All rights reserved. */

/*******************************************************************************

	Name:
	macsysdata

	Description:
	Print some operating system (OS) data.

	Synopsis:
	$ macsysdata [<arg(s)>]

	Arguments:
	<arg(s)>	optional argument(s)

	Returns:
	==0		for normal operation success
	!=0		some error

*******************************************************************************/

#include	<envstandards.h>	/* ordered first to configure */
#include	<sys/types.h>		/* POSIX® */
#include	<sys/sysctl.h>		/* MAXOS "macOS" specific */
#include	<unistd.h>		/* POSIX® */
#include	<fcntl.h>		/* POSIX® */
#include	<climits>		/* POSIX® */
#include	<cstddef>		/* CSTD */
#include	<cstdlib>		/* CSTD */
#include	<cstdio>		/* CSTD |printf(3c++)| */
#include	<string>		/* C++STD */
#include	<chrono>		/* C++STD */
#include	<iostream>		/* C++STD */
#include	<iomanip>		/* C++STD |hex(3c++)| + |setw(3c++)| */
#include	<clanguage.h>		/* LIBU */
#include	<usysbase.h>		/* LIBU */
#include	<usyscalls.h>		/* LIBU */
#include	<usupport.h>		/* LIBU */
#include	<umem.hh>		/* LIBU */
#include	<strnul.hh>		/* LIBU */
#include	<mapex.h>		/* LIBU */
#include	<localmisc.h>		/* LIBU |DIGBUFLEN| + |REALNAMELEN| */

#include	"zoffparts.h"		/* *local* */

#pragma		GCC dependency		"mod/ulibvals.ccm"
#pragma		GCC dependency		"mod/usysconf.ccm"

import ulibvals ;
import usysconf ;
import umisc ;				/* |snadd{x}(3u)| */
import ureserve ;			/* |sfbasename(2)| */

/* local defines */

#ifndef	PROVIDER
#define	PROVIDER		"Apple"
#endif


/* imported namespaces */

using std::string ;			/* type */
using std::istream ;			/* type */
using std::hex ;			/* subroutine */
using std::setw ;			/* subroutine? */
using libu::uloadavgd ;			/* subroutine */
using libu::snloadavgd ;		/* subroutine */
using libu::sncpy ;			/* subroutine */
using libu::snwcpy ;			/* subroutine */
using libu::rmchr ;			/* subroutine */
using libu::rmtrailchr ;		/* subroutine */
using libu::hasnotempty ;		/* subroutine */
using std::cout ;			/* variable */
using libu::umem ;			/* variable */


/* local typedefs */


/* external subroutines */


/* external variables */


/* local structures */

namespace {
    struct vars {
	int		maxpath ;
	int		maxline ;
	int		pagesz ;
	int		hostnamelen ;
	operator int () noex ;
    } ; /* end struct (vars) */
} /* end namespace */

namespace {
    enum proginfomems {
	proginfomem_start,
	proginfomem_finish,
	proginfomem_nproc,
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
	proginfo_co	nproc ;
	mainv		argv ;
	mainv		envv ;
	cchar		*pn = nullptr ;
	int		argc ;
	int		pm = 0 ;
	bool		ffound = false ;
	proginfo(int c,mainv a,mainv e) noex : argc(c), argv(a), envv(e) { 
	    start	(this,proginfomem_start) ;
	    finish	(this,proginfomem_finish) ;
	    nproc	(this,proginfomem_nproc) ;
	} ; /* end ctor */
	proginfo() noex : proginfo(0,nullptr,nullptr) { } ;
	void operator () (int c,mainv a,mainv e) noex {
	    argc = c ;
	    argv = a ;
	    envv = e ;
	} ; /* end method */
	int uname	() noex ;
	int sysoutstr	() noex ;
	int sysoutnum	(cchar *) noex ;
	int syshostname	() noex ;
	int lax		() noex ;
	int navail	() noex ;
	int nprocs	() noex ;
	int zoneinfo	() noex ;
    private:
	int istart	() noex ;
	int ifinish	() noex ;
	int inproc	() noex ;
	int getpn	(mainv) noex ;
    } ; /* end struct (proginfo) */
} /* end namespace */


/* forward references */


/* local variables */

#define	PROGMODES	\
	X(sysname,	"sysname"	)	\
	X(systype,	"systype"	)	\
	X(sysrelease,	"sysrelease"	)	\
	X(sysversion,	"sysversion"	)	\
	X(sysversionx,	"sysversionx"	)	\
	X(systime,	"systime"	)	\
	X(sysuuid,	"sysuuid"	)	\
	X(sysid,	"sysid"		)	\
	X(syshostname,	"syshostname"	)	\
	X(release,	"release"	)	\
	X(nodename,	"nodename"	)	\
	X(version,	"version"	)	\
	X(architecture,	"architecture"	)	\
	X(machine,	"machine"	)	\
	X(platform,	"platform"	)	\
	X(provider,	"provider"	)	\
	X(cpuvendor,	"cpuvendor"	)	\
	X(nisdomain,	"nisdomain"	)	\
	X(symfile,	"symfile"	)	\
	X(hostid,	"hostid"	)	\
	X(lax,		"lax"		)	\
	X(unixtime,	"unixtime"	)	\
	X(nproc,	"nproc"		)	\
	X(navail,	"navail"	)	\
	X(ncpu,		"ncpu"		)	\
	X(nprocs,	"nprocs"	)	\
	X(zoneinfo,	"zoneinfo"	)	\
	X(overlast,	nullptr		)

enum progmodes {
#define	X(e,n)	progmode_##e,
	PROGMODES
#undef	X
} ; /* end enum (progmodes) */

constexpr cpcchar	prognames[] = {
#define	X(e,n)	n,
	PROGMODES
#undef	X
} ; /* end array (prognames) */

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
} ; /* end array (mapexs) */

static vars		var ;
constexpr int		nlas = 3 ;	/* by long convention */


/* exported variables */


/* exported subroutines */

int main(int argc,con mainv argv,con mainv envv) {
	int		ex = EX_OK ;
	int		rs ;
	int		rs1 ;
	if (static cint rsv = var ; (rs = rsv) >= 0) ylikely {
	    if (proginfo pi(argc,argv,envv) ; (rs = pi.start) >= 0) {
                switch (pi.pm) {
                case progmode_sysname:
                case progmode_release:
                case progmode_nodename:
                case progmode_version:
		    rs = pi.uname() ;
		    break ;
                case progmode_systype:
                case progmode_sysversion:
                case progmode_sysversionx:
                case progmode_sysrelease:
                case progmode_architecture:
                case progmode_machine:
                case progmode_platform:
                case progmode_cpuvendor:
                case progmode_nisdomain:
                case progmode_sysuuid:
                case progmode_symfile:
                    rs = pi.sysoutstr() ;
                    break ;
                case progmode_provider:
		    printf("%s\n",PROVIDER) ;
		    break ;
                case progmode_sysid:
                    rs = pi.sysoutnum("kern.hostid") ;
                    break ;
                case progmode_syshostname:
		    rs = pi.syshostname() ;
		    break ;
	        case progmode_hostid:
		    {
		        clong id = gethostid() ;
		        {
			    cuint	uid = uint(id) ;
		            printf("%08X\n",uid) ;
		        } /* end block */
		    } /* end block */
		    break ;
	        case progmode_lax:
		    rs = pi.lax() ;
		    break ;
	        case progmode_systime:
	        case progmode_unixtime:
		    {
		        custime t = time(nullptr) ;
		        printf("%lu - %016lx\n",ulong(t),ulong(t)) ;
		    }
		    break ;
	        case progmode_nproc:
		    if ((rs = pi.nproc) >= 0) {
		        printf("%d\n",rs) ;
		    }
		    break ;
	        case progmode_navail:
	        case progmode_ncpu:
		    rs = pi.navail() ;
		    break ;
	        case progmode_nprocs:
		    rs = pi.nprocs() ;
		    break ;
	        case progmode_zoneinfo:
		    rs = pi.zoneinfo() ;
		    break ;
	        default:
		    rs = SR_BUGCHECK ;
		    break ;
                } /* end switch */
	        rs1 = pi.finish ;
	        if (rs >= 0) rs = rs1 ;
	    } /* end if (proginfo) */
	} /* end if (vars) */
	if ((rs < 0) && (ex == EX_OK)) {
	    ex = mapex(mapexs,rs) ;
	} /* end if (error) */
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

int proginfo::inproc() noex {
    	cnullptr	np{} ;
	size_t		vsz = sizeof(int32_t) ;
    	int		rs ;
	cchar		name[] = "hw.logicalcpu" ;
	if (int32_t v{} ; (rs = sysctlbyname(name,&v,&vsz,np,0uz)) >= 0) {
	    rs = intconv(v) ;
	} else {
	    rs = (neg errno) ;
	}
	return rs ;
} /* end method (proginfo::inproc) */

int proginfo::getpn(mainv names) noex {
	int		rs = SR_FAULT ;
	if (argv) ylikely {
	    rs = SR_NOMSG ;
	    if ((argc > 0) && argv[0]) ylikely {
		cchar	*arg0 = argv[0] ;
	        cchar	*bp{} ;
	        if (int bl ; (bl = sfbasename(arg0,-1,&bp)) > 0) {
		    if (cint pl = rmchr(bp,bl,'.') ; pl > 0) {
	                if ((pm = matstr(names,bp,pl)) >= 0) {
			    pn = names[pm] ;
		            rs = pm ;
	                } /* end if (matstr) */
		    } /* end if (non-zero positive progname) */
		} /* end if (have base-name) */
	    } /* end if (have first argument) */
	} /* end if (non-null) */
	return rs ;
} /* end method (proginfo::getpn) */

local int printnodename(cchar *valp) noex {
	int		rs = SR_OK ;
	if (cchar *tp = strochr(valp,'.')) {
	    strnul	s(valp,intconv(tp - valp)) ;
	    printf("%s\n",ccp(s)) ;
	} else {
	    printf("%s\n",ccp(valp)) ;
	} /* end */
	return rs ;
} /* end method (proginfo::printnodename) */

int proginfo::uname() noex {
	int		rs ;
	if (UTSNAME uts ; (rs = u_uname(&uts)) >= 0) ylikely {
	    cchar	*valp = nullptr ;
            switch (pm) {
            case progmode_sysname:
		valp = uts.sysname ;
		break ;
            case progmode_release:
		valp = uts.release ;
		break ;
            case progmode_nodename:
		rs = printnodename(uts.nodename) ;
		break ;
            case progmode_version:
		valp = uts.version ;
		break ;
	    } /* end switch */
	    if (valp) {
		printf("%s\n",valp) ;
	    } /* end */
	} /* end if (u_uname) */
	return rs ;
} /* end subroutine (proginfo::uname) */

int proginfo::sysoutstr() noex {
	cnullptr	np{} ;
	cnothrow	nt{} ;
	int		rs = SR_OK ;
	cchar		*name = nullptr ;
	switch (pm) {
	case progmode_architecture:
	    name = "hw.machine" ;
	    break ;
	case progmode_machine:
	    name = "machdep.cpu.brand_string" ;
	    break ;
	case progmode_platform:
	    name = "hw.model" ;
	    break ;
	case progmode_cpuvendor:
	    name = "machdep.cpu.vendor" ;
	    break ;
	case progmode_systype:
	    name = "kern.ostype" ;
	    break ;
	case progmode_sysrelease:
	    name = "kern.osrelease" ;
	    break ;
	case progmode_sysversion:
	    name = "kern.osversion" ;
	    break ;
	case progmode_sysversionx:
	    name = "kern.version" ;
	    break ;
	case progmode_nisdomain:
	    name = "kern.nisdomainname" ;
	    break ;
	case progmode_sysuuid:
	    name = "kern.uuid" ;
	    break ;
	case progmode_symfile:
	    name = "kern.symfile" ;
	    break ;
	default:
	    rs = SR_BUGCHECK ;
	    break ;
	} /* end switch */
	if ((rs >= 0) && name) ylikely {
	    cint	olen = var.maxpath ;
	    rs = SR_NOMEM ;
	    if (char *obuf = new(nt) char[olen+1] ; obuf) ylikely {
		size_t	rsz = size_t(olen) ; /* <- return value also */
		if ((rs = sysctlbyname(name,obuf,&rsz,np,0uz)) >= 0) ylikely {
		    cint	ol = int(rsz) ;
		    obuf[ol] = eos ;
		    printf("%s\n",obuf) ;
		} else {
		    rs = (neg errno) ;
		} /* end */
		delete [] obuf ;
	    } /* end if (new-char) */
	} /* end if (ok) */
	return rs ;
} /* end subroutine (proginfo::sysoutstr) */

int proginfo::sysoutnum(cchar *name) noex {
	cnullptr	np{} ;
	int		rs = SR_FAULT ;
	if (name) ylikely {
	    rs = SR_INVALID ;
	    if (name[0]) ylikely {
		size_t		vsz = sizeof(uint32_t) ;
		uint32_t	val{} ;
		if ((rs = sysctlbyname(name,&val,&vsz,np,0uz)) >= 0) {
		    printf("%d\n",val) ;
		} else {
		    rs = (neg errno) ;
		}
	    } /* end if (valid) */
	} /* end if (non-null) */
	return rs ;
} /* end subroutine (proginfo::sysoutnum) */

int proginfo::syshostname() noex {
    	cnothrow	nt{} ;
    	cint		hlen = var.hostnamelen ;
    	int		rs = SR_NOMEM ;
	if (char *hbuf = new(nt) char [hlen + 1]) {
	    if ((rs = u_gethostname(hbuf,hlen)) >= 0) {
		printf("%s\n",hbuf) ;
	    } /* end if (u_gethostname) */
	    delete [] hbuf ;
	} /* end if (m-a-d) */
	return rs ;
} /* end subroutine (proginfo::syshsotname) */

int proginfo::lax() noex {
	int		rs ;
	if (double dla[nlas] ; (rs = uloadavgd(dla,nlas)) >= 0) ylikely {
	    cint	prec = 1 ;
	    cint	dlen = DIGBUFLEN ;
	    char	dbuf[DIGBUFLEN + 1] ;
	    if ((rs = snloadavgd(dbuf,dlen,prec,dla,nlas)) >= 0) ylikely {
		printf("%s\n",dbuf) ;
	    } /* end */
	} /* end if (uloadavgd) */
	return rs ;
} /* end subroutine (proginfo::lax) */

int proginfo::navail() noex {
	cint		cmd = _SC_NPROCESSORS_ONLN ;
    	int		rs ;
	if ((rs = usysconfval(cmd)) >= 0) ylikely {
	    printf("%d\n",rs) ;
	} /* end */
	return rs ;
} /* end method (proginfo::avail) */

int proginfo::nprocs() noex {
    	cint		cmd = 0 ;
    	int		rs ;
	if ((rs = usys::usys_nprocs(cmd)) >= 0) ylikely {
	    printf("%d\n",rs) ;
	}
	return rs ;
} /* end method (proginfo::nprocs) */

local int zoneinfos(con std::chrono::sys_info &) noex ;

int proginfo::zoneinfo() noex {
    	int		rs = SR_OK ;
        try {
            cauto tzp = std::chrono::current_zone() ; // may throw
            cauto now = std::chrono::system_clock::now() ;
            cout << tzp->name() ;
            {
                cauto info = tzp->get_info(now) ;
		rs = zoneinfos(info) ;
	    } /* end block */
	} catch (const std::runtime_error &ex) {
            rs = SR_IO ;
            std::cerr << ex.what() << eol ;
	} catch (...) {
	    rs = SR_BADFMT ;
	} /* end if */
	return rs ;
} /* end method (proginfo::zoneinfo) */

local int zoneinfos(con std::chrono::sys_info &info) noex {
    	using namespace	std::chrono ;
    	int		rs ;
	int		rs1 ;
	seconds		s_off = seconds(info.offset) ;
	if (char *obuf ; (rs = umem.zn(&obuf)) >= 0) ylikely {
	    cauto roff = s_off.count() ;
	    cint olen = rs ;
	    {
		using zpa = zoffparts ;
		cint ro = conv<int>(neg roff) ;
	        if (zpa zo ; (rs = zo.set(ro)) >= 0) ylikely {
	            if ((rs = zo.mkstr(obuf,olen)) >= 0) ylikely {
		        cout << " " << info.abbrev ;
                        cout << " " << obuf ;
		        cout << eol ;
		    } /* end if (zoffparts_mkstr) */
		} /* end if (zoffparts_set) */
	    } /* end block */
	    rs1 = umem.free(obuf) ;
	    if (rs >= 0) rs = rs1 ;
	} /* end if (m-a-f) */
	return rs ;
} /* end subroutine (zoneinfos) */

int proginfo_co::operator () (int) noex {
	int	rs = SR_BUGCHECK ;
	if (op) ylikely {
	    switch (w) {
	    case proginfomem_start:
	        rs = op->istart() ;
	        break ;
	    case proginfomem_finish:
	        rs = op->ifinish() ;
	        break ;
	    case proginfomem_nproc:
	        rs = op->inproc() ;
	        break ;
	    } /* end switch */
	} /* end if (non-null) */
	return rs ;
} /* end method (proginfo_co::operator) */

vars::operator int () noex {
    	int		rs ;
	if ((rs = ulibval.maxpathlen) >= 0) ylikely {
	    maxpath = rs ;
	    if ((rs = ulibval.maxline) >= 0) ylikely {
		maxline = rs ;
	        if ((rs = ulibval.pagesz) >= 0) ylikely {
		    pagesz = rs ;
	            if ((rs = ulibval.hostnamelen) >= 0) ylikely {
			hostnamelen = rs ;
		    }
	        } /* end */
	    } /* end */
	} /* end */
    	return rs ;
} /* end method (vars::operator) */


