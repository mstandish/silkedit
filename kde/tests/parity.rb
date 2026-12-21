# Runs every change silkedit can make on a save with the Ruby engine, and prints one JSON line for each:
# {"op": [<engine-cli arguments>], "status": ..., "save": <the changed save, on success>}
# Used by parity.py.
module Rbcli
  # The engine only needs the logger
  def self.log
    @log ||= Class.new { %i[debug info warn error fatal].each { |level| define_method(level) { |*| nil } } }.new
  end
end

$LOAD_PATH.unshift(File.join(__dir__, '..', '..', 'lib'))
require 'colorize'
require 'json'
require 'silkedit'

# Answers the question about enemies that do not respawn, and skips the delay between them
module Silkedit::Sys
  class << self
    attr_accessor :answer
    def choose(*) = answer
  end
end
module Silkedit::Cheat::SilksongJournaler
  def sleep(*) = nil
end

text = Silkedit::Savegame::Packer.unpack(File.binread(ARGV.fetch(0)))
report = lambda do |op, &change|
  data = JSON.parse(text)
  status = begin
    change.call(data)
  rescue NoMethodError => e
    "error #{e.message}"
  end
  puts JSON.generate({ op: op, status: status, save: status == :success ? data : nil })
end

engine = Silkedit::Cheat::Engine.new(JSON.parse(text))
engine.list_cheats.each do |cheat|
  report.call(['cheat', cheat]) { |data| Silkedit::Cheat::Engine.new(data).apply_cheat(cheat) }
end
engine.list_zones.each do |zone|
  slug = zone[:slug]
  modes = { 'check' => {}, 'force' => { force_soft_reqs: true, enforce_min_act: false }, 'ignore' => { ignore_soft_reqs: true } }
  modes.each do |mode, options|
    report.call(['zone', slug, mode]) { |data| Silkedit::Cheat::Engine.new(data).zone_to(slug, **options) }
  end
end
tools = Silkedit::Cheat::SilksongAlwaysActive
tools.known_tools.each do |tool|
  report.call(['add', tool]) { |data| tools.add(data, tool) }
  report.call(['force-add', tool]) { |data| tools.add(data, tool, force: true) }
  report.call(['remove', tool]) { |data| tools.remove(data, tool) }
end
[false, true].product([false, true]).each do |add_unseen, include_fixed|
  report.call(['journal', add_unseen ? '1' : '0', include_fixed ? '1' : '0']) do |data|
    Silkedit::Sys.answer = include_fixed ? 'y' : 'n'
    Silkedit::Cheat::Engine.new(data).update_journal(should_update_kills_only: !add_unseen)
    :success
  end
end
