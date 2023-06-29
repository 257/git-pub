xml2 = dependency('libxml2')
curl = dependency('libcurl')
lg2_deps = [ xml2, curl ]

src = [
  'args.c',
  'common.c',
  'config.c',
  'rss.c',
  'rss_item.c',
  'url.c',
  'file.c',
]
objy += static_library('lg2', src,
		       include_directories : incdir,
		       dependencies: lg2_deps,)
