require 'yaml'

module Silkedit::Cheat
  # Always-active tools work without being equipped on a crest. The game keeps extra equipped tools in
  # playerData.ExtraToolEquips, which also holds the game's own extra slots. Only the entries named
  # AlwaysActive_<n> are read or changed here. Nothing here logs; the alwaysactive command reports the results.
  module SilksongAlwaysActive
    CONFIG = YAML.safe_load_file(File.join(Silkedit::LIBDIR, 'config', 'silksong', 'alwaysactive.yaml'))
    SLOT_PREFIX = CONFIG['slot_prefix'].freeze
    SLOT_COUNT = CONFIG['slots']
    # The tools that can be added without --force, by save name, with their in-game names
    TOOLS = CONFIG['tools'].freeze

    # Every tool name silkedit knows of, from the tool lists in cheatdata.yaml
    def self.known_tools
      @known_tools ||= begin
        cheats = YAML.safe_load_file(File.join(Silkedit::LIBDIR, 'config', 'silksong', 'cheatdata.yaml'))['cheats']
        cheats.values.flat_map { |cheat| cheat.dig('data', 'playerData', 'Tools', 'savedData') || [] }
              .map { |tool| tool['Name'] }.uniq.sort
      end
    end

    # Turns a tool name from the command line into the name the save uses. Both the save name and the in-game
    # name work. Case and apostrophes are ignored, and dashes or underscores can stand in for spaces.
    # `extra` adds save names to match against, such as tools already in a slot. Returns nil for unknown names.
    def self.resolve(name, extra = [])
      wanted = normalize(name)
      match = TOOLS.find { |save_name, game_name| normalize(save_name) == wanted || normalize(game_name) == wanted }
      return match.first unless match.nil?

      (known_tools + extra).find { |save_name| normalize(save_name) == wanted }
    end

    # "In-game name (save name)", or just the name when the two are the same
    def self.label(tool)
      game_name = TOOLS.fetch(tool, tool)
      game_name == tool ? tool : "#{game_name} (#{tool})"
    end

    def self.supported?(tool)
      TOOLS.key?(tool)
    end

    def self.owned?(data, tool)
      (data.dig('playerData', 'Tools', 'savedData') || []).any? { |entry| entry['Name'] == tool && entry.dig('Data', 'IsUnlocked') }
    end

    # The always-active slot entries in the save, ordered by number
    def self.slots(data)
      (data.dig('playerData', 'ExtraToolEquips', 'savedData') || [])
        .select { |entry| entry['Name'].to_s.start_with?(SLOT_PREFIX) }
        .sort_by { |entry| entry['Name'].delete_prefix(SLOT_PREFIX).to_i }
    end

    # The tools in the always-active slots, in slot order
    def self.active_tools(data)
      slots(data).map { |entry| entry.dig('Data', 'EquippedTool').to_s }.reject(&:empty?)
    end

    # Puts a tool in the first empty always-active slot. If no slot is empty, a new one is added with the lowest
    # free number. Without force, the tool has to be on the supported list and owned in the save.
    # Returns :success, :already_active, :no_tool, :not_supported, :not_owned or :no_free_slot.
    def self.add(data, name, force: false)
      tool = resolve(name)
      return :no_tool if tool.nil?
      return :already_active if active_tools(data).include?(tool)
      return :not_supported unless force || supported?(tool)
      return :not_owned unless force || owned?(data, tool)

      slot = slots(data).find { |entry| entry.dig('Data', 'EquippedTool').to_s.empty? }
      if slot.nil?
        used = slots(data).map { |entry| entry['Name'] }
        slot_name = Array.new(SLOT_COUNT) { |i| "#{SLOT_PREFIX}#{i}" }.find { |candidate| !used.include?(candidate) }
        return :no_free_slot if slot_name.nil?

        extra_equips = (data['playerData']['ExtraToolEquips'] ||= {})
        (extra_equips['savedData'] ||= []) << (slot = { 'Name' => slot_name })
      end
      slot_data = (slot['Data'] ||= {})
      slot_data['EquippedTool'] = tool
      slot_data['IsUnlocked'] = false unless slot_data.key?('IsUnlocked')
      :success
    end

    # Takes a tool out of every always-active slot it is in. The slots stay in the save, empty, as the mod
    # leaves them. Returns :success, :not_active or :no_tool.
    def self.remove(data, name)
      tool = resolve(name, active_tools(data))
      return :no_tool if tool.nil?

      holding = slots(data).select { |entry| entry.dig('Data', 'EquippedTool') == tool }
      return :not_active if holding.empty?

      holding.each { |entry| entry['Data']['EquippedTool'] = '' }
      :success
    end

    # Empties every always-active slot. Returns how many tools were removed.
    def self.clear(data)
      filled = slots(data).reject { |entry| entry.dig('Data', 'EquippedTool').to_s.empty? }
      filled.each { |entry| entry['Data']['EquippedTool'] = '' }
      filled.length
    end

    def self.normalize(name)
      name.to_s.downcase.delete("'’").tr('-_', '  ').squeeze(' ').strip
    end
    private_class_method :normalize
  end
end
