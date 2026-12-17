Rbcli.command 'alwaysactive' do
  description 'Makes tools always active, without equipping them on a crest'
  usage <<~USAGE
    <action>

    Actions:
      list               List the always-active tools, then the tools that can be added
      add <tool>...      Make one or more tools always active
      remove <tool>...   Stop one or more tools from being always active
      clear              Stop every tool from being always active

    A tool can be named by its in-game name or by its name in the save. Case and
    apostrophes are ignored. Quote names that have spaces, or use dashes instead:
      silkedit alwaysactive add "Magnetite Brooch" compass shard-pendant
  USAGE
  parameter :force, "Add tools that aren't owned yet or aren't on the supported list", type: :bool, default: false
  action do |opts, params, args, config, env|
    action = args.first
    unless %w[list add remove clear].include?(action)
      Rbcli.log.error "Unknown action: #{action}" unless action.nil? || action.empty?
      # Show the same help text as `alwaysactive --help`
      ARGV.replace(%w[alwaysactive --help])
      Rbcli::Parser.parse_command
      next
    end

    names = args[1..]
    if %w[add remove].include?(action) && names.empty?
      Rbcli.log.error "Name at least one tool: silkedit alwaysactive #{action} <tool>..."
      next
    end

    tools = Silkedit::Cheat::SilksongAlwaysActive
    s = Silkedit::Savegame::SaveFile.new(:silksong, opts[:savenum])
    s.load_from_dat

    if action == 'list'
      active = tools.active_tools(s.data)
      Rbcli.log.info "Always-active tools (#{active.length} of #{tools::SLOT_COUNT} slots used):"
      Rbcli.log.info(active.empty? ? '    none' : active.map { |tool| "    #{tools.label(tool).colorize(:green)}" }.join("\n"))
      Rbcli.log.info ''
      Rbcli.log.info 'Tools that can be added:'
      addable = tools::TOOLS.keys - active
      Rbcli.log.info(addable.empty? ? '    none' : addable.map do |tool|
        "    #{tools.label(tool)}#{tools.owned?(s.data, tool) ? '' : ' (not owned)'.colorize(:yellow)}"
      end.join("\n"))
      next
    end

    if action == 'clear'
      count = tools.clear(s.data)
      if count.zero?
        Rbcli.log.info 'No tools are always active'
        next
      end
      Rbcli.log.info "Cleared #{count} always-active #{count == 1 ? 'tool' : 'tools'}".colorize(:green)
      s.direct_backup
      s.save_to_dat
      next
    end

    statuses = names.map do |name|
      # Resolve before changing the save: once its slot is emptied, a tool silkedit doesn't know can't be matched
      tool = tools.resolve(name, tools.active_tools(s.data)) || name
      status = action == 'add' ? tools.add(s.data, name, force: params[:force]) : tools.remove(s.data, name)
      case status
      when :success
        Rbcli.log.info "#{action == 'add' ? 'Added' : 'Removed'} #{tools.label(tool)}".colorize(:green)
      when :already_active
        Rbcli.log.info "#{tools.label(tool)} is already always active"
      when :not_active
        Rbcli.log.info "#{tools.label(tool)} is not always active"
      when :no_tool
        Rbcli.log.warn "Unknown tool: #{name.colorize(:red)}. Run `silkedit alwaysactive list` to see the supported tools."
      when :not_supported
        Rbcli.log.warn "#{tools.label(tool).colorize(:red)} is not on the supported list. Use --(f)orce to add it anyway."
      when :not_owned
        Rbcli.log.warn "#{tools.label(tool).colorize(:red)} has not been obtained in this save. Use --(f)orce to add it anyway."
      when :no_free_slot
        Rbcli.log.error "Could not add #{tools.label(tool).colorize(:red)}: all #{tools::SLOT_COUNT} always-active slots are in use."
      else
        raise "Unknown status: #{status}"
      end
      status
    end

    if (statuses - %i[success already_active not_active]).any?
      Rbcli.log.info ''
      Rbcli.log.info "Some tools could not be #{action == 'add' ? 'added' : 'removed'}. Discarding changes."
      next
    end
    next unless statuses.include?(:success)

    s.direct_backup
    s.save_to_dat
  end
end
