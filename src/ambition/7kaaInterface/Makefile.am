noinst_LIBRARIES = lib7kaa-ambition-interface.a
lib7kaa_ambition_interface_a_SOURCES = \
  building.cc \
  config.cc \
  control.cc \
  diplomacy.cc \
  draw.cc \
  goods.cc \
  inn.cc \
  input.cc \
  lobby.cc \
  market.cc \
  menu.cc \
  polity.cc \
  population.cc \
  report.cc \
  score.cc \
  serialisation.cc \
  spy.cc \
  tooltip.cc \
  trade_stop.cc \
  unit.cc \
  # end

AM_CPPFLAGS = \
  -I$(top_srcdir)/include/ambition \
  -I$(top_srcdir)/include/ambition/7kaaInterface \
  # end

AM_CXXFLAGS = $(GLOBAL_CFLAGS)
AM_CXXFLAGS += $(AMBITION_CFLAGS)
AM_CXXFLAGS += $(SDL_CFLAGS)
