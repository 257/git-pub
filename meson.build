project('git-pub', 'c')

if get_option('buildtype').startswith('debug')
  add_project_arguments('-DDEBUG=1', language : 'c')
endif

objy = []
incdir = include_directories(['lg2'])
subdir('lg2')
subdir('libr2f')

git2 = dependency('libgit2')
magic = dependency('libmagic')
xslt = dependency('libxslt')
deps = [ git2, magic, xml2, xslt ]

cargs = [
  '-pedantic',
  '-Wall',
  '-Wextra',
  '-ggdb',
  '-O0',
  '-DSF_VISIBILITY',
  '-fvisibility=hidden',
  '-fno-strict-aliasing',
]

src = [ 'main.c', ]
executable('git-pub', src,
	    c_args : cargs,
	    dependencies : deps,
	    link_with : objy,
	    install : true,
	    install_dir : '/home/pmn/.local/bin',
	    include_directories : incdir,
)
