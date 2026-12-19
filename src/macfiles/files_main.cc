/* files_main SUPPORT (files) */
/* charset=ISO8859-1 */
/* lang=C++20 (conformance reviewed) */

/* enumerate filenames */
/* version %I% last-modified %G% */

#define	CF_DEBUG	0		/* debugging */
#define	CF_FILELINES	1		/* use |filelines(3uc)| */
#define	CF_SISUB	0		/* used |sisub(3u)| */
#define	CF_BMS		1		/* used Boyer-Moore search */

/* revision history:

	= 2017-03-21, David A-D- Morano
	This subroutine was originally written.

*/

/* Copyright © 2017 David A­D­ Morano.  All rights reserved. */

/*******************************************************************************

	Name:
	files_main

	Description:
	This program enumerates directories and files, and optionally
	performs some function on those files.

	Synopsis:
	main(int argc,mainv argv,mainv argv)

	Arguments:

	Returns:
	==0		for normal operation success (EX_OK)
	!=0		some error (! EX_OK)

*******************************************************************************/

#include	<envstandards.h>	/* ordered first to configure */
#include	<sys/stat.h>		/* POSIX */
#include	<unistd.h>		/* POSIX */
#include	<fcntl.h>		/* POSIX */
#include	<climits>		/* CSTD |INT_MAX| */
#include	<cstddef>		/* CSTD */
#include	<cstdlib>		/* CSTD */
#include	<cstdarg>		/* CSTD */
#include	<new>			/* C++STD placement-new */
#include	<bit>			/* C++STD */
#include	<string>		/* C++STD */
#include	<stringview>		/* C++STD */
#include	<filesystem>		/* C++STD */
#include	<algorithm>		/* C++STD |min(3c++)| + |max(3c++)| */
#include	<functional>		/* C++STD |boyer_moore(3c++)| */
#include	<regex>			/* C++STD */
#include	<iostream>		/* C++STD */
#include	<clanguage.h>		/* LIBU */
#include	<usysbase.h>		/* LIBU */
#include	<usyscalls.h>		/* LIBU */
#include	<strx.h>		/* LIBUC |strabbrerr(3uc)| */
#include	<strnul.hh>		/* LIBU */
#include	<ccfile.hh>		/* LIBU */
#include	<readln.hh>		/* LIBU */
#include	<filetypes.h>		/* LIBU */
#include	<mkchar.h>		/* LIBU */
#include	<mapex.h>		/* LIBU */
#include	<localmisc.h>		/* LIBU */
#include	<deb.hh>		/* LIBU |DEBPRINTF| */
#include	<filelinker.hh>		/* *local* */
#include	<isnot.h>		/* *local* */

#include	"files_show.h"
#include	"files_conf.h"

#pragma		GCC dependency		"mod/libutil.ccm"
#pragma		GCC dependency		"mod/ulibvals.ccm"
#pragma		GCC dependency		"mod/ureserve.ccm"
#pragma		GCC dependency		"mod/umisc.ccm"
#pragma		GCC dependency		"mod/strfilter.ccm"
#pragma		GCC dependency		"mod/argmgr.ccm"
#pragma		GCC dependency		"mod/fonce.ccm"
#pragma		GCC dependency		"mod/sif.ccm"
#pragma		GCC dependency		"mod/bitop.ccm"
#pragma		GCC dependency		"mod/tardir.ccm"
#pragma		GCC dependency		"mod/filerec.ccm"
#pragma		GCC dependency		"mod/modproc.ccm"
#pragma		GCC dependency		"mod/cmdutils.ccm"
#pragma		GCC dependency		"mod/deb.ccm"

import libutil ;			/* |lenstr(3u)| + |getlenstr(3u)| */
import ulibvals ;
import ureserve ;
import umisc ;				/* |mknpath{x}(3u)| */
import strfilter ;
import argmgr ;
import fonce ;
import sif ;
import bitop ;
import tardir ;
import filerec ;
import modproc ;
import cmdutils ;
import vecfnmat ;
import deb ;				/* |debprintf(3uc)| */

/* local defines */

#define	bmser		boyer_moore_searcher<std::string_view::iterator>
#define	VARDFN		"FILES_DFN"
#define	NENTS		1000

#ifndef	CF_DEBUG
#define	CF_DEBUG	0		/* debug */
#endif
#ifndef	CF_FILELINES
#define	CF_FILELINES	1		/* use |filelines()| */
#endif
#ifndef	CF_SISUB
#define	CF_SISUB	0		/* used |sisub(3u)| */
#endif
#ifndef	CF_BMS
#define	CF_BMS		0
#endif


/* imported namespaces */

namespace fs = std::filesystem ;

using fs::recursive_directory_iterator ; /* type */
using std::string ;			/* type */
using std::string_view ;		/* type */
using std::istream ;			/* type */
using std::regex ;			/* type */
using std::boyer_moore_searcher ;	/* type */
using std::bit_ceil ;			/* subroutine-template */
using std::search ;			/* subroutine */
using libu::snvprintf ;			/* subroutine */
using libu::cfdec ;			/* subroutine */
using libu::cfdeci ;			/* subroutine */
using libu::cfdect ;			/* subroutine */
using libu::rmeol ;			/* subroutine */
using libu::rmchr ;			/* subroutine */
using libu::sisub ;			/* subroutine */
using libu::strnochr ;			/* subroutines */
using libu::umem ;			/* variable */
using std::cin ;			/* variable */
using std::cout ;			/* variable */
using std::cerr ;			/* variable */


/* local typedefs */

typedef string_view			strview ;	/* type */
typedef recursive_directory_iterator	rdi ;		/* type */


/* external subroutines */


/* external variables */


/* local structures */

namespace {
    struct vars {
	int		maxpath ;
	int		maxline ;
	operator int () noex ;
    } ; /* end struct (vars) */
} /* end namespace */

namespace {
    enum proginfomems {
	proginfomem_start,
	proginfomem_finish,
	proginfomem_argbeg,
	proginfomem_argend,
	proginfomem_flistbeg,
	proginfomem_flistend,
	proginfomem_sufavail,
	proginfomem_sufready,
	proginfomem_overlast
    } ; /* end enum (proginfomems) */
    struct proginfo ;
    struct proginfo_fl {
	uint		ot:4 ;			/* module-name type-out */
	uint		uniqfile:1 ;		/* 'u' arg-opt */
	uint		uniqdir:1 ;		/* 'ud' arg-opt */
	uint		followarg:1 ;		/* 'H' arg-opt */
	uint		followall:1 ;		/* 'L' arg-opt */
	uint		exts:1 ;		/* extensions */
	uint		dirs:1 ;		/* target-directories */
	uint		afs:1 ;			/* argument-files */
	uint		pfs:1 ;			/* pattern-files */
	uint		afread:1 ;		/* argument-file-read */
	uint		argfile:1 ;		/* have an arg-file */
	uint		patfile:1 ;		/* have a  pat-file */
	uint		version:1 ;
	uint		help:1 ;
	uint		quiet:1 ;
	uint		verbose:1 ;
	uint		debug:1 ;
	uint		suffix:1 ;		/* have a suffix */
	uint		modes:1 ;		/* have a file-type */
	uint		seens:1 ;
	uint		links:1 ;
	uint		recs:1 ;
	uint		mods:1 ;
	uint		dup:1 ;			/* duplicate-file-record */
    } ; /* end struct (proginfo_fl) */
    struct proginfo_co {
	proginfo	*op = nullptr ;
	int		w = -1 ;
	void operator () (proginfo *p,int m) noex {
	    op = p ;
	    w = m ;
	} ; /* end */
	int operator () (int = 0) noex ;
	operator int () noex {
	    return operator () (0) ;
	} ; /* end */
    } ; /* end struct (proginfo_co) */
    struct proginfo {
	friend		proginfo_co ;
	proginfo_co	start ;
	proginfo_co	finish ;
	proginfo_co	argbeg ;
	proginfo_co	argend ;
	proginfo_co	flistbeg ;
	proginfo_co	flistend ;
	proginfo_co	sufavail ;
	proginfo_co	sufready ;
	proginfo_fl	fl{} ;
	strfilter	exts ;		/* file-extensions */
	tardir		dirs ;		/* target-directories */
	fonce		seen ;
	filerec		afs ;		/* files-argument */
	vecfnmat	pfs ;		/* files-pattern */
	filerec		recs ;
	filelinker	links ;
	modproc		mods ;
	string		pnstr ;
	bmser		*searcherp ;
	mainv		argv ;
	mainv		envv ;
	cchar		*pname	= nullptr ; /* program-name (derived) */
	char		*lbuf	= nullptr ;
	char		*pbuf	= nullptr ;
	char		*tbuf	= nullptr ;
	char		*axp	= nullptr ; /* allocated-memory */
	FILE		*ofp ;		/* output-file-pointer */
	time_t		tinow ;
	int		argc ;
	int		pm = -1 ;
	int		debuglevel = 0 ;
	int		llen = 0 ;
	int		plen = 0 ;
	int		tlen = 0 ;
	int		lines = 0 ;
	int		intyoung = 0 ;	/* younger inteval */
	int		mll = 76 ;
	ushort		modes = 0 ;	/* file-modes (matched) */
	bool		fexit = false ;
	proginfo(int c,con mainv a,con mainv e) noex : argc(c) {
	    start	(this,proginfomem_start) ;
	    finish	(this,proginfomem_finish) ;
	    argbeg	(this,proginfomem_argbeg) ;
	    argend	(this,proginfomem_argend) ;
	    flistbeg	(this,proginfomem_flistbeg) ;
	    flistend	(this,proginfomem_flistend) ;
	    sufavail	(this,proginfomem_sufavail) ;
	    sufready	(this,proginfomem_sufready) ;
	    argv = a ;
	    envv = e ;
	    fl.verbose = true ;
	    ofp = stdout ;
	} ; /* end ctor */
	proginfo() noex : proginfo(0,nullptr,nullptr) { } ;
	void operator () (int c,mainv a,mainv e) noex {
	    argc = c ;
	    argv = a ;
	    envv = e ;
	} ; /* end */
	int fileuniq	(custat *) noex ;
	int fileyounger	(custat *) noex ;
	int argproc	() noex ;
	int args	(argmgr *) noex ;
	int argoptstr	(argmgr *,int) noex ;
	int argoptlong	(argmgr *,cchar *,int) noex ;
	int argoptchr	(argmgr *,cchar *,int) noex ;
	int argpm	(argmgr *) noex ;
	int argfile	(argmgr *) noex ;
	int argfileread	(cchar *) noex ;
	int argpatfile	(argmgr *) noex ;
	int argprofile	(argmgr *) noex ;
	int argextload	(int) noex ;
	int argyounger	(argmgr *) noex ;
	int argsuf	(argmgr *) noex ;
	int argtype	(argmgr *) noex ;
	int argtardir	(argmgr *) noex ;
	int argstat	(cchar *,ustat *) noex ;
	int argprocer	(argmgr *) noex ;
	int argprocer_pos(argmgr *) noex ;
	int argprocer_af() noex ;
	int argprocer_in() noex ;
	int argreadin	() noex ;
	int argprocspec	(cchar *,int = -1) noex ;
	int argprocname	(cchar *,int = -1) noex ;
	int argdebug	(argmgr *) noex ;
	int preamble	() noex ;
	int proc_pmbeg	() noex ;
	int proc_pmend	(bool) noex ;
	int procdir	(custat *,cchar *,int = -1) noex ;
	int procdirsubs	(custat *,cchar *,int = -1) noex ;
	int procdirself	(custat *,cchar *,int = -1) noex ;
	int procent	(custat *,cchar *,int = -1) noex ;
	int proclink	(cchar *,custat *,cchar *,int) noex ;
	int procfile	(custat *,cchar *,int = -1) noex ;
	int procfiler	(custat *,cchar *,int = -1) noex ;
	int procfile_list(custat *,cchar *,int) noex ;
	int procfile_lc	(custat *,cchar *,int) noex ;
	int procfile_show(custat *,cchar *,int) noex ;
	int procfile_mods(custat *,cchar *,int) noex ;
	int procfile_tardirs(custat *,cchar *,int) noex ;
	int sufadd	(cchar *,int = -1) noex ;
	int sufhave	(cchar *,int) noex ;
	int modeadd	(cchar *,int) noex ;
	int modehave	(custat *) noex ;
	int pathave	(ccharp,int) noex ;
	int tardirbeg	() noex ;
	int tardirend	() noex ;
	int tardiravail	() noex ;
	int tardiradd	(cchar *,int) noex ;
	int modtypeout	(cchar *,int) noex ;
	int eprintf	(cchar *,...) noex ;
	int tardirs_beg() noex ;
	int tardirs_end	() noex ;
	int tardirs_albeg() noex ;
	int tardirs_alend() noex ;
	int tardirs_check() noex ;
	int argpatadd	(ccharp,int) noex ;
	int argpatready	() noex ;
    private:
	int istart	() noex ;
	int ifinish	() noex ;
	int getprogname	(con mainv,cc *,int) noex ;
	int getpn	(con mainv) noex ;
	int iargbeg	() noex ;
	int iargend	() noex ;
	int iflistbeg	() noex ;
	int iflistend	() noex ;
	int isufavail	() noex ;
	int isufready	() noex ;
    } ; /* end struct (proginfo) */
} /* end namespace */


/* forward references */

[[maybe_unused]]
local int	mkpdirs(cchar *,mode_t) noex ;
[[maybe_unused]]
local bool	hasnotgit(ccp,int) noex ;


/* local variables */

enum progmodes {
	progmode_files,
	progmode_filelines,
	progmode_filesyner,
	progmode_filelinker,
	progmode_filemods,
	progmode_depmods,
	progmode_showlines,
	progmode_overlast
} ; /* end enum (progmodes) */

constexpr cpcchar	prognames[] = {
	"files",
	"filelines",
	"filesyncer",
	"filelinker",
	"filemods",
	"depmods",
	"showlines",
	nullptr
} ; /* end array (prognames) */

enum argopts {
    	argopt_debug,
    	argopt_help,
    	argopt_version,
    	argopt_pm,
    	argopt_sn,
    	argopt_ef,
    	argopt_of,
    	argopt_af,
    	argopt_pf,
    	argopt_ud,
    	argopt_ot,
	argopt_overlast
} ; /* end enum (argopts) */

constexpr cpcchar	aonames[] = {
    	"DEBUG",
    	"HELP",
    	"VERSION",
    	"pm",
    	"sn",
    	"ef",
    	"of",
    	"af",
	"pf",
    	"ud",
    	"ot",
	nullptr
} ; /* end array (aonames) */

enum argoptlongs {
    	argoptlong_version,
	argoptlong_overlast
} ; /* end enum (argoptlongs) */

constexpr cpcchar	aolnames[] = {
    	"version",
	nullptr
} ; /* end array (aolnames) */

constexpr MAPEX		mapexs[] = {
    	{ SR_INVALID,	EX_USAGE },
	{ SR_NOENT,	EX_NOUSER },
	{ SR_AGAIN,	EX_TEMPFAIL },
	{ SR_DEADLK,	EX_TEMPFAIL },
	{ SR_NOLCK,	EX_TEMPFAIL },
	{ SR_TXTBSY,	EX_TEMPFAIL },
	{ SR_ACCESS,	EX_NOPERM },
	{ SR_PERM,	EX_NOPERM },
	{ SR_REMOTE,	EX_PROTOCOL },
	{ SR_NOSPC,	EX_TEMPFAIL },
	{ SR_INTR,	EX_INTR },
	{ SR_EXIT,	EX_TERM },
	{ SR_NOMSG,	EX_OSERR },
	{ SR_NOSYS,	EX_OSFILE },
	{ 0, 0 }
} ; /* end array (mapex) */

static vars		var ;
constexpr strview	strgit		(".git") ;
constexpr cchar		version[]	= "0.0.1" ; /* semantic-versioning */
constexpr int		nents		= NENTS ;
constexpr bool		f_debug		= CF_DEBUG ;
constexpr bool		f_filelines	= CF_FILELINES ;

template<typename ... Args>
local int mkpath(char *rbuf,Args ... args) noex {
	cint		na = npack(Args) ;
	int		rs ;
	if ((rs = var.maxpath) >= 0) ylikely {
	    rs = mknpathx(rbuf,rs,na,args ...) ;
	} /* end */
	return rs ;
} /* end if (mkpath) */

template<typename ... Args>
local int mkpathw(char *rbuf,Args ... args) noex {
	cint		na = npack(Args) ;
	int		rs ;
	if ((rs = var.maxpath) >= 0) ylikely {
	    rs = mknpathxw(rbuf,rs,na,args ...) ;
	} /* end */
	return rs ;
} /* end if (mkpathw) */

enum profnames {
	profname_code,
	profname_src,
	profname_dev,
	profname_doc,
	profname_overlast
} ; /* end enum (profnames) */

constexpr cpcchar	profarr[] = { /* "profile-array" */
	"code",
	"src",
	"dev",
	"doc",
	nullptr
} ; /* end array (profarr) */

constexpr cpcchar	exts_src[] = {
	"ee",
} ; /* end array */

constexpr cpcchar	exts_doc[] = {
	"txt",
	"man",
	"mm",
	"ms",
	"md",
	"mak",
	"map",
	"hlp"
} ; /* end array */

constexpr cpcchar	exts_code[] = {
    	"c",
	"cc",
	"ccm",
	"h",
	"hh",
	"s",
	"S",
	"sh",
	"ksh",
	"terms"
} ; /* end array */


/* exported variables */


/* exported subroutines */

int main(int argc,con mainv argv,con mainv envv) {
	strnul		spn = "files.x" ;
	int		ex = EX_OK ;
	int		rs ;
	int		rs1 ;
	if_conex (f_debug) {
	    if (ccp cp = getenv(VARDFN)) {
	        if ((rs = DEBOPEN(cp)) >= 0) {
	            DEBPRINTF("ent rs=%d\n",rs) ;
	        }
	    } /* end if (debugging */
	} /* end if_conex (f_debug) */
	if (static cint rsv = var ; (rs = rsv) >= 0) ylikely {
	    if (proginfo pi(argc,argv,envv) ; (rs = pi.start) >= 0) {
	        {
                    rs = pi.argproc() ;
	            if (pi.pname) spn = pi.pname ;
	        }
	        rs1 = pi.finish ;
	        if (rs >= 0) rs = rs1 ;
	    } /* end if (proginfo) */
	} /* end if (vars) */
	if ((ex == EX_OK) && (rs < 0)) {
            cchar fmt[] = "%s: error %s (%d)\n" ;
            fprintf(stderr,fmt,ccp(spn),strabbrerr(rs),rs) ;
	    ex = mapex(mapexs,rs) ;
	} /* end if (error) */
	DEBPRINTF("ret ex=%d rs=%d\n",ex,rs) ;
	return ex ;
} /* end subroutine (main) */


/* local subroutines */

local int proginfo_isearch(proginfo *pip) noex {
    	cnothrow	nt{} ;
    	int		rs = SR_NOMEM ;
	cauto		sitb = strgit.begin() ;
	cauto		site = strgit.end() ;
	if (auto p = new(nt) bmser(sitb,site)) ylikely {
	    pip->searcherp = p ;
	    rs = SR_OK ;
	}
	return rs ;
} /* end subroutine (proginfo_isearch) */

int proginfo::istart() noex {
	int		rs ;
	if ((rs = exts.start) >= 0) ylikely {
	    fl.exts = true ;
	    if ((rs = dirs.start) >= 0) ylikely {
		fl.dirs = true ;
		if ((rs = afs.start) >= 0) ylikely {
		    fl.afs = true ;
		    rs = proginfo_isearch(this) ;
		    if ((rs < 0) && fl.afs) {
			fl.afs = false ;
			afs.finish() ;
		    } /* end if (error) */
		} /* end if (afs.start) */
	        if ((rs < 0) && fl.dirs) {
		    fl.dirs = false ;
		    dirs.finish() ;
	        } /* end if (error) */
	    } /* end if (dirs.start) */
	    if ((rs < 0) && fl.exts) {
		fl.exts = false ;
		exts.finish() ;
	    } /* end if (error) */
	} /* end if (exts.start) */
	return rs ;
} /* end method (proginfo::istart) */

int proginfo::ifinish() noex {
    	int		rs = SR_OK ;
	int		rs1 ;
	if (searcherp) {
	    delete searcherp ;
	    searcherp = nullptr ;
	} /* end if (searcher) */
	if (fl.pfs) {
	    rs1 = pfs.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.pfs = false ;
	} /* end */
	if (fl.afs) {
	    rs1 = afs.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.afs = false ;
	} /* end */
	if (fl.dirs) {
	    rs1 = dirs.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.dirs = false ;
	} /* end */
	if (fl.exts) {
	    rs1 = exts.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.exts = false ;
	} /* end */
	return rs ;
} /* end method (proginfo::ifinish) */

int proginfo::getprogname(con mainv names,cc *sp,int sl) noex {
    	int		rs = SR_NOMSG ;
	if ((pm = matstr(names,sp,sl)) >= 0) ylikely {
	    pname = names[pm] ;
	    rs = pm ;
	} /* end */
	return rs ;
} /* end method (proginfo::getprogname) */

int proginfo::getpn(con mainv names) noex {
    	cint		pnlen = intconv(pnstr.size()) ;
	int		rs = SR_NOMSG ;
	cchar		*bp{} ; /* used-multiple */
	DEBPRINTF("ent\n") ;
	if (int bl = pnlen ; bl > 0) {
	    bp = pnstr.c_str() ;
	    rs = getprogname(names,bp,bl) ;
	} else if ((argc > 0) && argv[0]) {
	    cchar	*argz = argv[0] ;
	    if ((bl = sfbasename(argz,-1,&bp)) > 0) {
		if (cint rl = rmchr(bp,bl,'.') ; rl > 0) {
		    rs = getprogname(names,bp,rl) ;
		}
	    } /* end if (sfbasename) */
	} /* end if */
	DEBPRINTF("ret rs=%d\n",rs) ;
	return rs ;
} /* end method (proginfo::getpn) */

int proginfo::iargbeg() noex {
    	int		rs ;
	{
	    rs = tardirbeg() ;
	}
	return rs ;
} /* end method (proginfo::iargbeg) */

int proginfo::iargend() noex {
    	int		rs = SR_OK ;
	int		rs1 ;
	{
	    rs1 = tardirend() ;
	    if (rs >= 0) rs = rs1 ;
	}
	return rs ;
} /* end method (proginfo::iargend) */

int proginfo::iflistbeg() noex {
    	int		rs = SR_OK ;
	switch (pm) {
	case progmode_files:
	case progmode_filelines:
	case progmode_showlines:
	    if ((rs = seen.start(nents)) >= 0) ylikely {
	        fl.seens = true ;
	    }
	    break ;
	case progmode_filemods:
	case progmode_depmods:
	    if ((rs = seen.start(nents)) >= 0) ylikely {
	        fl.seens = true ;
		if ((rs = mods.start) >= 0) ylikely {
	            fl.mods = true ;
		}
		if (rs < 0) {
		    fl.seens = false ;
		    seen.finish() ;
		} /* end if (error) */
	    } /* end if (seen-start) */
	    break ;
	case progmode_filesyner:
	    if ((rs = recs.start) >= 0) ylikely {
	        fl.recs = true ;
	    }
	    break ;
	case progmode_filelinker:
	    if ((rs = links.start) >= 0) ylikely {
	        fl.links = true ;
	    }
	    break ;
	} /* end switch */
	return rs ;
} /* end method (proginfo::iflistbeg) */

int proginfo::iflistend() noex {
    	int		rs = SR_OK ;
	int		rs1 ;
	if (fl.recs) {
	    rs1 = recs.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.recs = false ;
	} /* end */
	if (fl.links) {
	    rs1 = links.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.links = false ;
	} /* end */
	if (fl.seens) {
	    rs1 = seen.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.seens = false ;
	} /* end */
	if (fl.mods) {
	    rs1 = mods.finish ;
	    if (rs >= 0) rs = rs1 ;
	    fl.mods = false ;
	} /* end */
	return rs ;
} /* end method (proginfo::iflistend) */

int proginfo::argproc() noex {
	int		rs ;
	int		rs1 ;
	int		c = 0 ;
	if ((rs = argbeg) >= 0) {
	    if (argmgr am(argc,argv) ; (rs = am.start) >= 0) ylikely {
	        if ((rs = args(&am)) >= 0) ylikely {
		    if ((rs = preamble()) > 0) ylikely {
	                if ((rs = flistbeg) >= 0) ylikely {
			    {
		                rs = argprocer(&am) ;
		                c = rs ;
			    }
		            rs1 = flistend ;
		            if (rs >= 0) rs = rs1 ;
		        } /* end if (flist) */
	            } /* end if (preamble) */
	        } /* end if (arg) */
	        rs1 = am.finish ;
	        if (rs >= 0) rs = rs1 ;
	    } /* end if (argmgr) */
	    rs1 = argend ;
	    if (rs >= 0) rs = rs1 ;
	} /* end if (arg) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argproc) */

int proginfo::args(argmgr *amp) noex {
    	int		rs ;
	while ((rs = amp->arg) > 0) {
	    if (cc *sp ; (rs = amp->argopt(&sp)) > 1) {
		if (int wi ; (wi = matstro(aonames,2,sp,rs)) >= 0) {
		    rs = argoptstr(amp,wi) ;
		} else {
		    rs = argoptchr(amp,sp,rs) ;
		} /* end if (matstro) */
	    } else if (rs == 1) {
		rs = argoptchr(amp,sp,rs) ;
	    } else if ((rs >= 0) && ((rs = amp->argoptlong(&sp)) > 0)) {
		rs = argoptlong(amp,sp,rs) ;
	    } /* end */
	    if ((rs < 0) || amp->fargoptdone) break ;
	} /* end while */
	return rs ;
} /* end method (proginfo::args) */

int proginfo::argoptstr(argmgr *amp,int wi) noex {
    	int		rs = SR_OK ;
	DEBPRINTF("ent\n") ;
	switch (wi) {
	case argopt_version:
	    fl.version = true ;
	    break ;
	case argopt_debug:
	    debuglevel = 1 ;
	    fl.debug = true ;
	    break ;
	case argopt_help:
	    fl.help = true ;
	    break ;
	case argopt_pm:
	    rs = argpm(amp) ;
	    break ;
	case argopt_sn:
	    if (cc *cp ; (rs = amp->argval(&cp)) > 0) {
	        rs = 0 ;
	    } /* end */
	    break ;
	case argopt_af:
	    rs = argfile(amp) ;
	    break ;
	case argopt_pf:
	    rs = argpatfile(amp) ;
	    break ;
	case argopt_ud:
	    fl.uniqdir = true ;
	    break ;
	case argopt_ot:
	    if (cc *cp ; (rs = amp->argval(&cp)) > 0) {
	        rs = modtypeout(cp,rs) ;
	    } /* end */
	    break ;
	} /* end switch */
	DEBPRINTF("ret rs=%d\n",rs) ;
	return rs ;
} /* end method (proginfo::argoptstr) */

int proginfo::argoptlong(argmgr *amp,cchar *sp,int sl) noex {
	int		rs = SR_OK ;
	(void) amp ;
	if (int wi ; (wi = matstro(aolnames,2,sp,sl)) >= 0) ylikely {
	    switch (wi) {
	    case argoptlong_version:
		fl.version = true ;
		break ;
	    } /* end switch */
	} else {
            eprintf("invalid option\n") ;
	    rs = SR_INVALID ;
	} /* end if (matstro) */
	return rs ;
} /* end method (proginfo::argoptlong) */

int proginfo::argoptchr(argmgr *amp,cchar *sp,int sl) noex {
    	int		rs = SR_OK ;
	while (sl-- && *sp) {
	    switch (cint key = mkchar(*sp++) ; key) {
	    case 'D':
		rs = argdebug(amp) ;
		break ;
	    case 'H':
		fl.followarg = true ;
		break ;
	    case 'L':
		fl.followall = true ;
		break ;
	    case 'Q':
		fl.quiet = true ;
		break ;
	    case 'V':
		fl.version = true ;
		break ;
	    case 'd':
		rs = argtardir(amp) ;
		break ;
	    case 'q':
		fl.verbose = false ;
		break ;
	    case 'p':
		rs = argprofile(amp) ;
		break ;
	    case 's':
	    case 'x':
		rs = argsuf(amp) ;
		break ;
	    case 't':
		rs = argtype(amp) ;
		break ;
	    case 'u':
		fl.uniqfile = true ;
		break ;
	    case 'v':
		fl.verbose = true ;
		break ;
	    case 'y':
		DEBPRINTF("younger\n") ;
		rs = argyounger(amp) ;
		break ;
	    default:
		rs = SR_INVALID ;
		break ;
	    } /* end switch */
	    if (rs < 0) break ;
	} /* end while */
	return rs ;
} /* end method (proginfo::argoptchr) */

int proginfo::argfile(argmgr *amp) noex {
    	int		rs ;
	int		c = 0 ;
	DEBPRINTF("ent\n") ;
	if (cc *sp ; (rs = amp->argval(&sp)) >= 0) ylikely {
    	    sif		so(sp,rs,',') ;
	    cchar	*cp ;
	    fl.argfile = true ;
	    for (int cl ; (rs >= 0) && ((cl = so(&cp)) > 0) ; ) {
		if ((cp[0] == '-') && (cmpstrw("-",cp,cl) == 0)) {
		    fl.afread = true ;
		} else {
		    DEBPRINTF("afs.add ->\n") ;
	            rs = afs.add(cp,cl) ;
		    c += rs ;
		    DEBPRINTF("afs.add rs=%d\n",rs) ;
		} /* end if */
	    } /* end for */
	} /* end if (argval) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argfile) */

int proginfo::argpatfile(argmgr *amp) noex {
    	int		rs ;
	int		c = 0 ;
	DEBPRINTF("ent\n") ;
	if (cc *sp ; (rs = amp->argval(&sp)) >= 0) ylikely {
    	    sif		so(sp,rs,',') ;
	    cchar	*cp ;
	    fl.patfile = true ;
	    for (int cl ; (rs >= 0) && ((cl = so(&cp)) > 0) ; ) {
	        rs = argpatadd(cp,cl) ;
		c += rs ;
	    } /* end for */
	} /* end if (argval) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argpatfile) */

int proginfo::argpatadd(cchar *sp,int sl) noex {
    	int		rs ;
	int		c = 0 ;
	if ((rs = argpatready()) >= 0) {
	    if (strnul fn(sp,sl) ; fn.fok) {
	        rs = pfs.addfile(fn) ;
		c += rs ;
	    } /* end if (strnul) */
	} /* end if (argpatready) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argpatadd) */

int proginfo::argpatready() noex {
    	int		rs = SR_OK ;
	if (! fl.pfs) {
	    if ((rs = pfs.start) >= 0) {
		fl.pfs = true ;
	    }
	}
	return rs ;
} /* end method (proginfo::argpatready) */

int proginfo::argfileread(cchar *fn) noex {
    	cnothrow	nt{} ;
    	int		rs ;
	int		rs1 ;
	int		c = 0 ; /* return-value */
	DEBPRINTF("ent fn=%s\n",fn) ;
	if ((rs = var.maxpath) >= 0) ylikely {
	    cint	rlen = rs ;
	    rs = SR_NOMEM ;
	    if (char *rbuf = new(nt) char[rlen + 1]) ylikely {
                if (ccfile rf ; (rs = rf.open(fn,"r")) >= 0) ylikely {
                    while ((rs = rf.readln(rbuf,rlen)) > 0) {
		        if (cint rl = rmeol(rbuf,rs) ; rl > 0) {
                            rs = argprocspec(rbuf,rl) ;
                            c += rs ;
		        } /* end */
			if (rs < 0) break ;
                    } /* end while */
                    rs1 = rf.close ;
                    if (rs >= 0) rs = rs1 ;
                } /* end if (ccfile) */
	        delete [] rbuf ;
	    } /* end if (m-a-f) */
	} /* end if (var.maxpath) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
    	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argfileread) */

int proginfo::argprofile(argmgr *amp) noex {
    	int		rs ;
	int		c = 0 ; /* return-value */
	if (cc *sp ; (rs = amp->argval(&sp)) >= 0) ylikely {
    	    sif		so(sp,rs,',') ;
	    cchar	*cp ;
	    for (int cl ; (rs >= 0) && ((cl = so(&cp)) > 0) ; ) {
	        if (int mi ; (mi = matstro(profarr,2,cp,cl)) >= 0) {
		    rs = argextload(mi) ;
		    c += rs ;
		} else {
		    strnul ps(cp,cl) ;
		    eprintf("profile=%s not-supported\n",ccp(ps)) ;
		    rs = SR_INVALID ;
	        } /* end if (matstro) */
	    } /* end for (sif) */
	} /* end if (argval) */
    	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argprofile) */

int proginfo::argextload(int pi) noex {
    	int		rs = SR_OK ;
	int		c = 0 ; /* return-value */
	switch (pi) {
	case profname_src:
	    for (cauto &sn : exts_src) {
	        rs = sufadd(sn) ;
	        c += rs ;
	        if (rs < 0) break ;
	    } /* end for */
	    falldown ;
	case profname_doc:
	case profname_dev:
	    for (cauto &sn : exts_doc) {
	        rs = sufadd(sn) ;
	        c += rs ;
	        if (rs < 0) break ;
	    } /* end for */
	    if (pi == profname_doc) break ;
	    falldown ;
	case profname_code:
	    for (cauto &sn : exts_code) {
	        rs = sufadd(sn) ;
	        c += rs ;
	        if (rs < 0) break ;
	    } /* end for */
	    break ;
	} /* end switch */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argextload) */

int proginfo::argyounger(argmgr *amp) noex {
    	int		rs = SR_OK ;
	if (cc *sp ; (rs = amp->argval(&sp)) >= 0) ylikely {
	    DEBPRINTF("got sp=>%s<\n",sp) ;
	    if (int v ; (rs = cfdect(sp,rs,&v)) >= 0) ylikely {
	        DEBPRINTF("got v=>%d<\n",v) ;
		if (v > 0) {
		    tinow = time(nullptr) ;
		    intyoung = v ;
		}
	    } /* end if (cfdec) */
	} /* end if (get-arg-value) */
	return rs ;
} /* end method (proginfo::argyounger) */

int proginfo::argsuf(argmgr *amp) noex {
    	int		rs ;
	if (cc *cp ; (rs = amp->argval(&cp)) >= 0) ylikely {
	    rs = sufadd(cp,rs) ;
	} /* end if (argval) */
	return rs ;
} /* end method (proginfo::argsuf) */

int proginfo::argpm(argmgr *amp) noex {
    	int		rs ;
	if (cc *cp ; (rs = amp->argval(&cp)) >= 0) ylikely {
	    try {
	        strview s(cp,rs) ;
	        pnstr = s ;
	    } catch (...) {
		rs = SR_NOMEM ;
	    } /* end if (error) */
	} /* end if (argval) */
	return rs ;
} /* end method (proginfo::argpm) */

int proginfo::argtype(argmgr *amp) noex {
    	int		rs ;
	if (cc *cp ; (rs = amp->argval(&cp)) >= 0) ylikely {
	    rs = modeadd(cp,rs) ;
	} /* end if (argval) */
	return rs ;
} /* end method (proginfo::argtype) */

int proginfo::argtardir(argmgr *amp) noex {
    	int		rs ;
	if (cc *cp ; (rs = amp->argval(&cp)) >= 0) ylikely {
	    rs = tardiradd(cp,rs) ;
	} /* end if (argval) */
	return rs ;
} /* end method (proginfo::argtardir) */

int proginfo::argstat(cchar *fn,ustat *sbp) noex {
    	int		rs = SR_FAULT ;
	if (fn && sbp) ylikely {
	    if (fl.followarg || fl.followall) {
	        rs = u_stat(fn,sbp) ;
	    } else {
	        rs = u_lstat(fn,sbp) ;
	    } /* end */
	} /* end if (non-null) */
	return rs ;
} /* end method (proginfo::argstat) */

int proginfo::preamble() noex {
    	int		rs ;
	int		fcont = false ; /* return-value */
	if ((rs = getpn(prognames)) >= 0) {
	    if ((rs = sufready) >= 0) {
                if (fl.version) {
                    rs = eprintf("version=%s\n",version) ;
                } else {
                    if (debuglevel) {
                        if (rs >= 0) {
                            rs = eprintf("pm=%s\n",pname) ;
                        } /* end */
                        if (rs >= 0) {
                            rs = eprintf("debuglevel=%d\n",debuglevel) ;
                        } /* end */
                    } /* end if (debuglevel) */
                    fcont = true ;
                } /* end if */
                if (rs >= 0) ylikely {
                    switch (pm) {
                    case progmode_filemods:
                    case progmode_depmods:
                        if (debuglevel) {
                            cint mi = fl.ot ;
                            cchar *fmt = "modtypeout=%s\n" ;
                            rs = eprintf(fmt,modoutnames[mi]) ;
                        } /* end if (debuglevel) */
                        break ;
                    } /* end switch */
                } /* end if (ok) */
	    } /* end if (proginfo::sufready) */
	} /* end if (proginfo::getpn) */
	return (rs >= 0) ? fcont : rs ;
} /* end method (proginfo::preamble) */

int proginfo::argprocer(argmgr *amp) noex {
	int		rs = SR_OK ;
	int		rs1 ;
	int		c = 0 ;
	if ((argc > 1) && (fl.argfile || ((rs = amp->count) > 0))) {
	    if ((rs = proc_pmbeg()) > 0) {
		if ((rs = argprocer_pos(amp)) >= 0) ylikely {
		    c += rs ;
		    if ((rs = argprocer_af()) >= 0) ylikely {
		        c += rs ;
			rs = argprocer_in() ;
		        c += rs ;
		    } /* end if (argprocer_af) */
		} /* end if (argprocer_pos) */
	        rs1 = proc_pmend(rs < 0) ;
	        if (rs >= 0) rs = rs1 ;
	    } /* end if (proc_pm) */
	} /* end if (have argument) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argprocer) */

int proginfo::argprocer_pos(argmgr *amp) noex {
    	int		rs ;
	int		c = 0 ;
        if ((rs = amp->count) > 0) ylikely {
            for (cauto &fn : *amp) {
                if (fn && fn[0]) {
                    rs = argprocspec(fn) ;
                    c += rs ;
                } /* end if */
                if ((rs < 0) || fexit || (fn == nullptr)) break ;
            } /* end for */
        } /* end if (argmgr_count) */
	return (rs >= 0) ? c : rs ;
} /* end subroutine (proginfo::argprocer_pos) */

int proginfo::argprocer_af() noex {
    	int		rs = SR_OK ;
	int		rs1 ;
	int		c = 0 ;
	DEBPRINTF("ent\n") ;
	if (fl.afs) {
	    if (filerec_cur cur ; (rs = afs.curbeg(&cur)) >= 0) ylikely {
		const filerec_ent *ep ;
		while ((rs = afs.curenum(&cur,&ep)) > 0) {
		    if (ep) {
		        cchar *fn = ep->fname ;
		        DEBPRINTF("fn=%s\n",fn) ;
	                rs = argfileread(fn) ;
		        c += rs ;
		    }
		    if (rs < 0) break ;
		} /* end while */
	        rs1 = afs.curend(&cur) ;
	        if (rs >= 0) rs = rs1 ;
	    } /* end if (cursor) */
	} /* end if (fl.afs) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
	return (rs >= 0) ? c : rs ;
} /* end subroutine (proginfo::argprocer_af) */

int proginfo::argprocer_in() noex {
    	int		rs = SR_OK ;
	int		c = 0 ;
	if (fl.afread) {
	    rs = argreadin() ;
	    c += rs ;
	} /* end */
	return (rs >= 0) ? c : rs ;
} /* end subroutine (proginfo::argprocer_in) */

int proginfo::proc_pmbeg() noex {
    	cnullptr	np{} ;
	cnothrow	nt{} ;
	int		rs = SR_OK ;
	int		fcontinue = (! fexit) ; /* return-value */
	switch (pm) {
        case progmode_files:
	    break ;
        case progmode_filelines:
        case progmode_showlines:
	    if ((rs = var.maxline) >= 0) {
	        llen = rs ;
		rs = SR_NOMEM ;
	        if ((lbuf = new(nt) char[llen + 1]) != np) {
		    rs = SR_OK ;
	        } else {
		    llen = 0 ;
		} /* end */
	    } /* end block */
	    break ;
        case progmode_filesyner:
        case progmode_filelinker:
	    rs = tardirs_beg() ;
	    break ;
	} /* end switch */
	return (rs >= 0) ? fcontinue : rs ;
} /* end subroutine (proginfo::proc_pmbeg) */

int proginfo::proc_pmend(bool ferr) noex {
	int		rs = SR_OK ;
	switch (pm) {
        case progmode_filelines:
		if ((! ferr) && fl.verbose) {
		    cout << lines << eol ;
		} /* end if (verbose) */
		falldown ;
        case progmode_showlines:
	    if (lbuf) {
		delete [] lbuf ;
		lbuf = nullptr ;
	        llen = 0 ;
	    } /* end if (end lines) */
	    break ;
        case progmode_filesyner:
        case progmode_filelinker:
	    rs = tardirs_end() ;
	    break ;
	} /* end switch */
	return rs ;
} /* end subroutine (proginfo::proc_pmend) */

int proginfo::argreadin() noex {
	cnothrow	nt{} ;
	int		rs ;
	int		c = 0 ;
	DEBPRINTF("ent\n") ;
	if ((rs = var.maxpath) >= 0) ylikely {
	    cint rlen = rs ;
	    rs = SR_NOMEM ;
	    if (char *rbuf = new(nt) char[rlen + 1]) ylikely {
	        while ((rs = readln(&cin,rbuf,rlen)) > 0) ylikely {
		    if (cint rl = rmeol(rbuf,rs) ; rl > 0) ylikely {
		        rs = argprocspec(rbuf,rl) ;
			c += rs ;
		    } /* end */
		    if (rs < 0) break ;
	        } /* end if (reading lines) */
	        delete [] rbuf ;
	    } /* end if (m-a-f) */
	} /* end if (var.maxpath) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argreadin) */

int proginfo::argprocspec(cchar *sp,int sl) noex {
    	int		rs = SR_OK ;
	int		c = 0 ;
        if (sp[0] == '-') {
            if (sp[1] == eos) {
                fl.afread = true ;
            } /* end */
        } else {
            rs = argprocname(sp,sl) ;
            c += rs ;
        } /* end */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argprocspec) */

int proginfo::argprocname(cchar *sp,int sl) noex {
	strnul		fn(sp,sl) ;
	int		rs ;
	int		c = 0 ;
	DEBPRINTF("ent\n") ;
	if (ustat sb ; (rs = argstat(fn,&sb)) >= 0) ylikely {
	    switch (filetypes ft = filetype(sb.st_mode) ; ft) {
	    case filetype_dir:
		rs = procdir(&sb,sp,sl) ;
		c = rs ;
		break ;
	    case filetype_reg:
	    case filetype_blk:
	    case filetype_chr:
	    case filetype_lnk:
	    case filetype_fifo:
	    case filetype_name:
	    case filetype_sock:
		rs = procfile(&sb,sp,sl) ;
		c = rs ;
		break ;
	    default:
		break ;
	    } /* end switch */
	} else {
	    eprintf("not-accessible=%s\n",ccp(fn)) ;
	} /* end if (argstat) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::argprocname) */

int proginfo::procdir(custat *sbp,cchar *sp,int µsl) noex {
    	int		rs = SR_OK ;
	int		c = 0 ; /* return-value */
	if (int sl ; (sl = getlenstr(sp,µsl)) > 0) ylikely {
	    if (sp[0] != '.') {
	        if ((rs = procdirsubs(sbp,sp,sl)) >= 0) {
		    c += rs ;
		    rs = procdirself(sbp,sp,sl) ;
		    c += rs ;
	        } /* end if (procdirsubs) */
	    } /* end if (non-empty) */
	} /* end if (getlenstr) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procdir) */

int proginfo::procdirsubs(custat *sbp,cchar *sp,int sl) noex {
    	using enum	fs::path::format ;
    	using enum	fs::directory_options ;
    	int		rs = SR_OK ;
	int		c = 0 ; /* return-value */
	(void) sbp ;
	if (sl && sp[0] && (sp[0] != '.')) {
    	    fs::directory_options dopt = skip_permission_denied ;
	    try {
		std::error_code ec ;
	        fs::path p(sp,(sp + sl),native_format) ;
		if (fl.followall) {
    	            dopt |= follow_directory_symlink ;
		} /* end if */
		{
		    rdi it(p,dopt,ec) ; /* Recursive-Directory-Iterator */
		    for (cauto &de : it) {
			const fs::path depath = de ;
			{
			    cchar *fn = depath.c_str() ;
			    if (ustat sb ; (rs = u_lstat(fn,&sb)) >= 0) {
				rs = procent(&sb,fn) ;
			        c = rs ;
			    } /* end */
			} /* end block */
			if (rs < 0) break ;
		    } /* end for */
		} /* end block */
	    } catch (...) {
		rs = SR_NOMEM ;
	    } /* end if (error) */
	} /* end if (non-empty) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procdirsubs) */

int proginfo::procdirself(custat *sbp,cchar *sp,int sl) noex {
    	return procfile(sbp,sp,sl) ;
} /* end method (proginfo::procdirself) */

#if	CF_BMS
int proginfo::procent(custat *sbp,cchar *sp,int µsl) noex {
    	int		rs = SR_OK ;
	if (int sl ; (sl = getlenstr(sp,µsl)) > 0) ylikely {
	    cauto ite = search(sp,(sp + sl),*searcherp) ;
	    if (ite == (sp + sl)) {
	        rs = procfile(sbp,sp,sl) ;
	    } /* end if (not-dir) */
	} /* end if (getlenstr) */
	return rs ;
} /* end method (proginfo::procent) */
#else /* CF_BMS */
int proginfo::procent(custat *sbp,cchar *sp,int µsl) noex {
    	int		rs = SR_OK ;
	if (int sl ; (sl = getlenstr(sp,µsl)) > 0) ylikely {
	    if (hasnotgit(sp,sl)) {
	        rs = procfile(sbp,sp,sl) ;
	    } /* end if (not-dir) */
	} /* end if (getlenstr) */
	return rs ;
} /* end method (proginfo::procent) */
#endif /* CF_BMS */

int proginfo::procfile(custat *sbp,cchar *sp,int sl) noex {
    	int		rs = SR_OK ;
	int		c = 0 ;
	if (debuglevel > 0) {
	    if (strnul fn(sp,sl) ; fn.fok) {
	       rs = DEBPRINTF("file=%s\n",ccp(fn)) ;
	    }
	} /* end if (debuglevel) */
	if (rs >= 0) ylikely {
	    if ((! fl.suffix) || ((rs = sufhave(sp,sl)) > 0)) {
		DEBPRINTF("mid1 rs=%d\n",rs) ;
	        if ((! fl.modes) || (rs = modehave(sbp)) > 0) {
		    DEBPRINTF("mid2 rs=%d\n",rs) ;
		    if ((intyoung == 0) || (rs = fileyounger(sbp)) > 0) {
		        DEBPRINTF("mid3 rs=%d\n",rs) ;
	                if ((! fl.uniqfile) || ((rs = fileuniq(sbp)) > 0)) {
		            DEBPRINTF("mid4 rs=%d\n",rs) ;
			    if ((! fl.patfile) || ((rs = pathave(sp,sl)) > 0)) {
		                DEBPRINTF("mid5 rs=%d\n",rs) ;
			        rs = procfiler(sbp,sp,sl) ;
			        c = rs ;
			    } /* end if (pathave) */
	                } /* end if (fileuniq) */
		    } /* end if (fileyounger) */
	        } /* end if (modehave) */
	    } /* end if (sufhave) */
	} /* end if (ok) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procfile) */

int proginfo::procfiler(custat *sbp,cchar *sp,int sl) noex {
    	int		rs = SR_OK ;
	if (debuglevel > 0) {
	    if (strnul fn(sp,sl) ; fn.fok) {
	       rs = DEBPRINTF("file=%s\n",ccp(fn)) ;
	    }
	} /* end if (debuglevel) */
	if (rs >= 0) ylikely {
            switch (pm) {
            case progmode_files:
                rs = procfile_list(sbp,sp,sl) ;
                break ;
            case progmode_filelines:
                rs = procfile_lc(sbp,sp,sl) ;
                break ;
            case progmode_showlines:
                rs = procfile_show(sbp,sp,sl) ;
                break ;
            case progmode_filemods:
            case progmode_depmods:
                rs = procfile_mods(sbp,sp,sl) ;
                break ;
            case progmode_filesyner:
            case progmode_filelinker:
                rs = procfile_tardirs(sbp,sp,sl) ;
                break ;
            } /* end switch */
	    if (rs < 0) {
	        strnul es(sp,sl) ;
	        DEBPRINTF("file=>%s<\n",ccp(es)) ;
	    } /* end if (error) */
	} /* end if (ok) */
	return rs ;
} /* end method (proginfo::procfiler) */

int proginfo::procfile_list(custat *,cchar *sp,int sl) noex {
	int		rs = SR_OK ;
	int		c = 0 ;
	if (sp) ylikely {
	    if (fl.verbose) {
		rs = SR_NOMEM ;
	        if (strnul fn(sp,sl) ; fn.fok) {
		    rs = SR_OK ;
	            cout << ccp(fn) << eol ;
		} /* end if (strnul) */
	    } /* end if (verbose) */
	    c += 1 ;
	} /* end if (non-null) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procfile_list) */

local int findlines(char *lbuf,int llen,cchar *fn) noex {
    	int		rs ;
	int		rs1 ;
	int		nl = 0 ;
        if (ccfile rf ; (rs = rf.open(fn,"r")) >= 0) ylikely {
            while ((rs = rf.readln(lbuf,llen)) > 0) {
                nl += 1 ;
            } /* end while */
            rs1 = rf.close ;
            if (rs >= 0) rs = rs1 ;
        } /* end if (ccfile) */
	return (rs >= 0) ? nl : rs ;
} /* end subroutine (findlines) */

int proginfo::procfile_lc(custat *sbp,cchar *sp,int sl) noex {
	int		rs = SR_OK ;
	int		c = 0 ;
	if (sbp && sp && sl) ylikely {
	    if (S_ISREG(sbp->st_mode)) {
	        if (strnul fn(sp,sl) ; fn.fok) {
		    c += 1 ;
		    if_conex (f_filelines) {
		        rs = filelines(fn) ;
		        lines += rs ;
		    } else {
		        rs = findlines(lbuf,llen,fn) ;
		        lines += rs ;
		    } /* end if_conex (f_filelines) */
		} /* end if (strnul) */
	    } /* end if (is-reg) */
	} /* end if (non-null) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procfile_lc) */

int proginfo::procfile_show(custat *sbp,cchar *sp,int sl) noex {
	int		rs = SR_OK ;
	int		c = 0 ;
	if (sbp && sp && sl) ylikely {
	    if (S_ISREG(sbp->st_mode)) {
	        if (strnul fn(sp,sl) ; fn.fok) {
		    c += 1 ;
		    rs = files_show(fn,mll) ;
		} /* end if (strnul) */
	    } /* end if (is-reg) */
	} /* end if (non-null) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procfile_show) */

int proginfo::procfile_mods(custat *sbp,cchar *sp,int sl) noex {
	int		rs = SR_FAULT ;
	int		c = 0 ;
	if_conex (f_debug) if (debon) {
	    strnul se(sp,sl) ;
	    DEBPRINTF("ent sl=%d s=>%s<\n",sl,ccp(se)) ;
	} /* end if_conex (f_debug) */
	if (sp) ylikely {
	    rs = SR_OK ;
	    if (S_ISREG(sbp->st_mode)) {
	        if (fl.verbose) {
		    rs = SR_NOMEM ;
	            if (strnul fn(sp,sl) ; fn.fok) ylikely {
			if ((rs = mods.procfile(fn)) >= 0) {
			    cint ot = fl.ot ;
			    c += rs ;
			    rs = mods.procout(ofp,ot) ;
			} /* end if (mods::procfile) */
		    } /* end if (modproc::procfile) */
	        } /* end if (verbose) */
	    } /* end if (regular file) */
	} /* end if (non-null) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procfile_mods) */

int proginfo::procfile_tardirs(custat *sbp,cchar *sp,int sl) noex {
    	int		rs ;
	int		rs1 ;
	int		c = 0 ;
	DEBPRINTF("ent\n") ;
	(void) sbp ;
	(void) sp ;
	(void) sl ;
	if (tardir_cur cur ; (rs = dirs.curbeg(&cur)) >= 0) {
	    for (cchar *dp ; (rs = dirs.curenum(&cur,&dp)) > 0 ; ) {
		if_conex (f_debug) if (debon) {
		    strnul ps(dp,rs) ;
		    DEBPRINTF("curenum rs=%d dir=%s\n",rs,ccp(ps)) ;
		} /* end if_conex (f_debug) */
		switch (pm) {
		case progmode_filelinker:
		    rs = proclink(dp,sbp,sp,sl) ;
		    break ;
#ifdef	COMMENT
		case progmode_filesyner:
		    rs = procsymc(dp,sbp,sp,sl) ;
		    break ;
#endif /* COMMENT */
		default:
		    rs = SR_OK ;
		} /* end switch */
		c += rs ;
		if (rs < 0) break ;
	    } /* end for */
	    rs1 = dirs.curend(&cur) ;
	    if (rs >= 0) rs = rs1 ;
	} /* end if (tardir::cursor) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
    	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::procfile_tardirs) */

/* suffix */
int proginfo::isufavail() noex {
    	int		rs = SR_OK ;
	if (! fl.exts) {
	    if ((rs = exts.start) >= 0) {
	        fl.exts = true ;
	    } /* end */
	} /* end if (initialization needed) */
	return rs ;
} /* end method (proginfo::isufavail) */

/* suffix */
int proginfo::sufadd(cchar *sp,int sl) noex {
    	int		rs = SR_OK ;
	int		c = 0 ;
	if ((rs = sufavail) >= 0) {
    	    sif		so(sp,sl,',') ;
	    cchar	*cp ;
	    for (int cl ; (rs >= 0) && ((cl = so(&cp)) > 0) ; ) {
	        if ((rs = exts.add(cp,cl)) > 0) {
		    c += rs ;
		    fl.suffix = true ;
	        }
	    } /* end for */
	} /* end if (sufavail) */
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::sufadd) */

/* suffix */
int proginfo::isufready() noex {
    	int		rs = SR_OK ;
	if (fl.suffix) {
	    rs = exts.ready ;
	} /* end if */
    	return rs ;
} /* end method (proginfo::isufready) */

/* suffix */
int proginfo::sufhave(cchar *sp,int sl) noex {
    	int		rs = SR_OK ;
	int		f = true ; /* return-value */
	if (fl.suffix) {
	    cchar	*cp ;
	    f = false ;
	    if (int cl ; (cl = sfext(sp,sl,&cp)) > 0) {
	        rs = exts.have(cp,cl) ;
		f = rs ;
	    } /* end if (sfext) */
	} /* end if (suffix check) */
	DEBPRINTF("ret rs=%d f=%u\n",rs,f) ;
	return (rs >= 0) ? f : rs ;
} /* end method (proginfo::sufhave) */

/* file-mode */
int proginfo::modeadd(cchar *sp,int sl) noex {
    	sif		so(sp,sl,',') ;
    	int		rs = SR_OK ;
	int		c = 0 ; /* return-value */
	cchar		*cp ;
	if_conex (f_debug) {
	    strnul s(sp,sl) ;
	    DEBPRINTF("ent sl=%d s=>%s<\n",sl,ccp(s)) ;
	} /* end if_conex (f_debug) */
	for (int cl ; (rs >= 0) && ((cl = so(&cp)) > 0) ; ) {
	    int	dt = -1 ;
	    if_conex (f_debug) if (debon) {
		strnul sm(cp,cl) ;
	        DEBPRINTF("piece cl=%d cp=>%s<\n",cl,ccp(sm)) ;
	    } /* end if_conex (f_debug) */
	    switch (cint ch = mkchar(*cp) ; ch) {
	    case 'f':
	    case 'p':
		dt = DT_FIFO ;
		break ;
	    case 'c':
		dt = DT_CHR ;
		break ;
	    case 'd':
		dt = DT_DIR ;
	 	break ;
	    case 'n':
		dt = DT_NAME ;
	 	break ;
	    case 'b':
		dt = DT_BLK ;
	 	break ;
	    case 'r':
		dt = DT_REG ;
		break ;
	    case 'l':
		dt = DT_LNK ;
		break ;
	    case 's':
		dt = DT_SOCK ;
		break ;
	    case 'w':
		dt = DT_WHT ;
		break ;
	    default:
		rs = SR_INVALID ;
		break ;
	    } /* end switch */
	    if (dt >= 0) {
		fl.modes = true ;
		bitop_set(modes,dt) ;
	        c += 1 ;
	    } /* end if */
	} /* end for */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::modeadd) */

/* file-mode */
int proginfo::modehave(custat *sbp) noex {
    	int		rs = SR_OK ;
	int		f = true ;
	if (fl.modes) {
    	    cint ft = filetype(sbp->st_mode) ;
	    f = bitop_tst(modes,ft) ;
	} /* end if */
    	return (rs >= 0) ? f : rs ;
} /* end method (proginfo::modehave) */

/* patterns */
int proginfo::pathave(cchar *sp,int sl) noex {
    	int		rs = SR_OK ;
	int		f = true ;
	DEBPRINTF("ent\n") ;
	if (fl.pfs) {
	    rs = pfs.match(sp,sl) ;
	    f = (rs > 0) ;
	    DEBPRINTF("vecfnmat.match rs=%d\n",rs) ;
	} /* end if (patter check) */
	DEBPRINTF("ret rs=%d f=%u\n",rs,f) ;
	return (rs >= 0) ? f : rs ;
} /* end method (proginfo::pathave) */

/* tardir */
int proginfo::tardirbeg() noex {
    	int		rs = SR_OK ;
	if (! fl.dirs) {
	    if ((rs = dirs.start) >= 0) {
	        fl.dirs = true ;
	    } /* end */
	} /* end if (initialization needed) */
	return rs ;
} /* end method (proginfo::tardirbeg) */

/* tardir */
int proginfo::tardirend() noex {
    	int		rs = SR_OK ;
	if (fl.dirs) {
	    if ((rs = dirs.finish()) >= 0) {
	        fl.dirs = false ;
	    } /* end */
	} /* end if (was initialized) */
	return rs ;
} /* end method (proginfo::tardirend) */

/* tardir */
int proginfo::tardiravail() noex {
    	int		rs = SR_OK ;
	if (! fl.dirs) {
	    rs = tardirbeg() ;
	} /* end if */
	return rs ;
} /* end method (proginfo::tardiravail) */

/* tardir */
int proginfo::tardiradd(cchar *sp,int sl) noex {
    	int		rs ;
	int		c = 0 ;
	if_conex (f_debug) {
	    strnul ds(sp,sl) ;
	    DEBPRINTF("ent tardir=%s\n",ccp(ds)) ;
	} /* end if (f_debug) */
	if ((rs = tardiravail()) >= 0) {
	    sif so(sp,sl,',') ;
	    cchar *cp ;
	    for (int cl ; (cl = so(&cp)) > 0 ; ) {
		if_conex (f_debug) {
		    strnul s(cp,cl) ;
		    DEBPRINTF("dir=%s\n",ccp(s)) ;
		} /* end if_conex (f_debug) */
    	        rs = dirs.add(cp,cl) ;
		c += rs ;
		if (rs < 0) break ;
	    } /* end for */
	} /* end if (tardiravail) */
	DEBPRINTF("ret rs=%d c=%d\n",rs,c) ;
    	return (rs >= 0) ? c : rs ;
} /* end method (proginfo::tardiradd) */

int proginfo::proclink(cchar *dp,custat *sbp,cchar *sp,int sl) noex {
    	return links.linktar(dp,sbp,sp,sl) ;
} /* end method (proginfo::proclink) */

int proginfo::fileuniq(custat *sbp)  noex {
    	int		rs = 1 ; /* default indicates "uniq" */
	if (fl.uniqfile) {
	    rs = seen.checkin(sbp) ;
	} /* end */
	return rs ;
} /* end method (proginfo::fileuniq) */

int proginfo::fileyounger(custat *sbp)  noex {
    	int		rs = 1 ; /* default indicates YES */
	if (intyoung) {
	    custime timod = sbp->st_mtime ;
	    rs = 0 ;		/* NO */
	    if (double tdiff = difftime(tinow,timod) ; tdiff < intyoung) {
		rs = 1 ;	/* YES */
	    } /* end if (younger determination) */
	} /* end */
	return rs ;
} /* end method (proginfo::fileyounger) */

int proginfo::modtypeout(cchar *cp,int cl)  noex {
    	constexpr uint	nouts = modout_overlast ;
    	int		rs = SR_INVALID ;
	if (cint mi = matstro(modoutnames,1,cp,cl) ; mi >= 0) {
	    cint tmask = (bit_ceil(nouts) - 1) ;
	    rs = SR_OK ;
	    fl.ot = uchar(mi & tmask) ;	/* avoiding GCC complaint */
	} /* end if (matstro) */
	return rs ;
} /* end method (proginfo::modtypeout) */

int proginfo::argdebug(argmgr *amp) noex {
    	int		rs = SR_OK ;
	debuglevel = 1 ;
	if (amp->fargoptval) {
	    if (cchar *cp ; (rs = amp->argval(&cp)) > 0) {
		if ((rs = optval(cp,rs)) >= 0) {
		    debuglevel = rs ;
		}
	    } /* end if (argmgr::argoptval) */
	} /* end if (fargoptval) */
	return rs ;
} /* end method (proginfo::argdebug) */

int proginfo::eprintf(cchar *fmt,...) noex {
    	cnothrow	nt{} ;
    	va_list		ap ;
    	int		rs = SR_FAULT ;
	int		len = 0 ;
	if (fmt) ylikely {
	    rs = SR_INVALID ;
	    if (fmt[0]) ylikely {
	        va_beg(ap,fmt) ;
	        if ((rs = var.maxline) >= 0) ylikely {
		    cint µllen = rs ;
		    rs = SR_NOMEM ;
		    if (char *µlbuf = new(nt) char[µllen + 1]) {
			if ((rs = snvprintf(µlbuf,µllen,fmt,ap)) >= 0) {
			    cerr << pname << ": " << µlbuf ;
			    len = rs ;
			} /* end if (snvprintf) */
			delete [] µlbuf ;
		    } /* end if (new-char) */
	        } /* end if (var.maxline) */
	        va_end(ap) ;
	    } /* end if (non-empty) */
	} /* end if (non-null) */
	return (rs >= 0) ? len : rs ;
} /* end method (proginfo::eprintf) */

int proginfo::tardirs_beg() noex {
    	int		rs ;
	if ((rs = tardirs_albeg()) >= 0) ylikely {
	    rs = tardirs_check() ;
	    if (rs < 0) {
		tardirs_alend() ;
	    } /* end if (error) */
	} /* end if (tardirs_albeg) */
	return rs ;
} /* end method (proginfo::tardirs_beg) */

int proginfo::tardirs_end() noex {
	return tardirs_alend() ;
} /* end method (proginfo::tardirs_end) */

int proginfo::tardirs_albeg() noex {
    	cnullptr	np{} ;
	cnothrow	nt{} ;
    	int		rs ;
	int		ai = 2 ;	/* number of allocation subparts */
	if ((rs = var.maxpath) >= 0) ylikely {
	    cint maxpath = rs ;
	    cint sz = ((rs + 1) * ai) ;
	    rs = SR_NOMEM ;
	    if ((axp = new(nt) char[sz]) != np) {
		pbuf = (axp + ((plen + 1) * --ai)) ;
		tbuf = (axp + ((plen + 1) * --ai)) ;
		plen = maxpath ;
	        tlen = maxpath ;
		rs = SR_OK ;
	    } /* end if (new-{x}buf) */
	} /* end if (var.maxpath) */
	return rs ;
} /* end method (proginfo::tardirs_albeg) */

int proginfo::tardirs_alend() noex {
    	int		rs = SR_OK ;
	if (axp) {
	    delete [] axp ;
	    axp = nullptr ;
	    pbuf = nullptr ;
	    tbuf = nullptr ;
	    plen = 0 ;
	    tlen = 0 ;
	} /* end if (deleting allocated-memory) */
	return rs ;
} /* end method (proginfo::tardirs_alend) */

int proginfo::tardirs_check() noex {
	int		rs = SR_OK ;
	int		rs1 ;
	if_conex (false) {
	    if (tardir_cur cur ; (rs = dirs.curbeg(&cur)) >= 0) {
	        for (cchar *dp ; (rs = dirs.curenum(&cur,&dp)) > 0 ; ) {
		    rs = SR_OK ;
		    if (rs < 0) break ;
	        } /* end for */
	        rs1 = dirs.curend(&cur) ;
	        if (rs >= 0) rs = rs1 ;
	    } /* end if (tardir-cursor) */
	} /* end if_conex (false) */
	return rs ;
} /* end method (proginfo::tardirs_check) */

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
	    case proginfomem_argbeg:
	        rs = op->iargbeg() ;
	        break ;
	    case proginfomem_argend:
	        rs = op->iargend() ;
	        break ;
	    case proginfomem_flistbeg:
	        rs = op->iflistbeg() ;
	        break ;
	    case proginfomem_flistend:
	        rs = op->iflistend() ;
	        break ;
	    case proginfomem_sufavail:
	        rs = op->isufavail() ;
	        break ;
	    case proginfomem_sufready:
	        rs = op->isufready() ;
	        break ;
	    } /* end switch */
	} /* end if (non-null) */
	return rs ;
} /* end method (proginfo_co::operator) */

/* make *parent* directories as needed */
[[maybe_unused]]
local int mkpdirs(cchar *tarfname,mode_t dm) noex {
	int		rs = SR_OK ;
	int		rs1 ;
	int		rv = 0 ; /* return-value */
	cchar		*dp ;
	if (int dl ; (dl = sfdirname(tarfname,-1,&dp)) > 0) {
	    if ((rs = var.maxpath) >= 0) {
		cint dsz = (rs + 1)  ;
	        if (char *dbuf ; (rs = umem.mall(dsz,&dbuf)) >= 0) {
	            if ((rs = mkpath(dbuf,dp,dl)) >= 0) {
	                if ((rs = u_unlink(dbuf)) >= 0) {
		            rs = SR_OK ;
		        } else if (isNotPresent(rs)) {
		            rs = SR_OK ;
		        } /* end if */
		        if (rs >= 0) {
	                    rs = u_mkdirs(dbuf,dm) ;
		            rv = rs ;
		        } /* end if (ok) */
	            } /* end if (mkpath) */
	            rs1 = umem.free(dbuf) ;
	            if (rs >= 0) rs = rs1 ;
	        } /* end if (m-a-f) */
	    } /* end if (var.maxpath) */
	} else {
	    rs = SR_NOENT ;
	} /* end if (error) */
	return (rs >= 0) ? rv : rs ;
} /* end subroutine (mkpdirs) */

vars::operator int () noex {
    	int		rs ;
	if ((rs = ulibval.maxpathlen) >= 0) {
	    maxpath = rs ;
	    if ((rs = ulibval.maxline) >= 0) {
		maxline = rs ;
	    } /* end */
	} /* end */
    	return rs ;
} /* end method (vars::operator) */

#if	CF_SISUB
local bool hasnotgit(ccp sp,int sl) noex {
    	return sisub(sp,sl,".git") < 0 ;
} /* end subroutine (hasnotgit) */
#else
local bool hasnotgit(ccp sp,int sl) noex {
    bool f = true ;
    if (ccp tp = strnochr(sp,sl,'.')) {
	if (sl -= intconv((tp + 1) - sp) ; sl >= 3) {
	    f = (cmpstrn((tp + 1),"git",3) != 0) ;
	}
    } /* end if */
    return f ;
} /* end subroutine (hasnotgit) */
#endif /* CF_SISUB */


