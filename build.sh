#!/bin/sh
colour()(
	"$@" |sed $'s,.*,\e[31m&\e[m,'
)

my_name="${PWD##*/}"
build_dir="/tmp/build/$my_name"
# vi meson.build;
export CC=clang MESON_FORCE_BACKTRACE=1
# meson setup --buildtype=debug "$build_dir" || exit
meson setup --buildtype=release "$build_dir" || exit
# meson compile -C $build_dir || exit
meson install -C "$build_dir" || exit
ln -s "$build_dir/compile_commands.json" . || true

pub=~/pub
cd $pub || exit
# chan_id='UCupvZG-5ko_eiXAupbDfxWw'
# chan_id='UCM2f_VCu4GG93J0hIN41Wiw'
# chan_id='UCrp_UI8XtuYfpiqluWLD7Lw'
# pasta granie
# chan_id='UCedsqpl7jaIb8BiaUFuC9KQ'
# eater
# chan_id="UCRzPUBhXUZHclB7B5bURFXw"
# jedaal
# chan_id="@AndroidDevelopers"
# chan_id="@ChathamHouse10"
# chan_id="@aljazeeraenglish"
# chan_id="@CNBCtelevision"
chan_id="@normanfinkelstein-kx5qm"
# chan_id="urn-3_15"
repo=$pub/$chan_id
host=https://www.utubeipod.xyz
# port=8080
xmlbase=$host/$chan_id
set -x
git -C $repo pub --format rss --output $repo/feed.xml --xmlbase $xmlbase
exit

# git -C $pub/ifeedu add -u || exit
# git -C $pub/ifeedu commit --amend --no-edit || exit
# git -C $pub/ifeedu push --mirror || exit

# git pub item foo
# git pub add --verbose foo
# git pub item \
	# foo/Learn_The_Basics_On_Gymnastic_Rings_Beginner_Workout-zkY6MM_dLo4.mp4
# git pub item \
#	foo/Learn_The_Basics_On_Gymnastic_Rings_Beginner_Workout-zkY6MM_dLo4.conf
# git pub notes \
#	--author author \
#	--category category \
#	--comments comment \
#	--description \
#	--enclosure \
#	--guid \
#	--link http://localhost/foo/Learn_The_Basics_On_Gymnastic_Rings_Beginner_Workout-zkY6MM_dLo4.mp4 \
#	--pubData \
#	--source \
#	--title title \
#	foo/Learn_The_Basics_On_Gymnastic_Rings_Beginner_Workout-zkY6MM_dLo4.mp4
# gdb -- ${build_dir}/${my_name} notes --file $PWD/item.conf foo/Learn_The_Basics_On_Gymnastic_Rings_Beginner_Workout-zkY6MM_dLo4.mp4
# git pub notes --file $PWD/item.conf foo/Learn_The_Basics_On_Gymnastic_Rings_Beginner_Workout-zkY6MM_dLo4.mp4
# git pub ls-files
# git pub publish
# colour rm -v /tmp/${my_name}.xml; git pub rss
# git pub rss
# mv /tmp/${my_name}.xml $repo/
# cat /tmp/${my_name}.xml
