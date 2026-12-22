# frozen_string_literal: true

RSpec.describe Silkedit::Cheat::SilksongAlwaysActive do
  let(:tools) { described_class }

  # A minimal save: two owned tools, one tool seen but not obtained, one empty always-active slot and one slot
  # that belongs to the game
  def build_save
    {
      'playerData' => {
        'Tools' => {
          'savedData' => [
            { 'Name' => 'Compass', 'Data' => { 'IsUnlocked' => true } },
            { 'Name' => 'Rosary Magnet', 'Data' => { 'IsUnlocked' => true } },
            { 'Name' => 'Bone Necklace', 'Data' => { 'IsUnlocked' => false } }
          ]
        },
        'ExtraToolEquips' => {
          'savedData' => [
            { 'Name' => 'AlwaysActive_0', 'Data' => { 'EquippedTool' => '', 'IsUnlocked' => false } },
            { 'Name' => 'Defend1', 'Data' => { 'EquippedTool' => 'Dazzle Bind', 'IsUnlocked' => false } }
          ]
        }
      }
    }
  end

  let(:save) { build_save }
  let(:entries) { save['playerData']['ExtraToolEquips']['savedData'] }
  let(:game_entry) { entries.find { |entry| entry['Name'] == 'Defend1' } }

  it 'only supports tools silkedit knows of' do
    expect(tools::TOOLS.keys - tools.known_tools).to be_empty
  end

  it 'has a slot for every supported tool' do
    tools::TOOLS.each_key { |tool| expect(tools.add(save, tool, force: true)).to eq(:success) }
    expect(tools.active_tools(save)).to match_array(tools::TOOLS.keys)
  end

  describe '.resolve' do
    it 'accepts in-game names and save names' do
      expect(tools.resolve('Magnetite Brooch')).to eq('Rosary Magnet')
      expect(tools.resolve('Rosary Magnet')).to eq('Rosary Magnet')
    end

    it 'ignores case and apostrophes, and reads dashes as spaces' do
      expect(tools.resolve('dead bugs purse')).to eq('Dead Mans Purse')
      expect(tools.resolve('MAGNETITE-BROOCH')).to eq('Rosary Magnet')
    end

    it 'tells a tool from its upgrade' do
      expect(tools.resolve('claw mirror')).to eq('Dazzle Bind')
      expect(tools.resolve('claw mirrors')).to eq('Dazzle Bind Upgraded')
      expect(tools.resolve('druids eye')).to eq('Mosscreep Tool 1')
      expect(tools.resolve('druids eyes')).to eq('Mosscreep Tool 2')
    end

    it 'returns nil for unknown names' do
      expect(tools.resolve('Not A Tool')).to be_nil
    end
  end

  describe '.add' do
    it 'fills the first empty slot' do
      expect(tools.add(save, 'Magnetite Brooch')).to eq(:success)
      expect(entries.first).to eq('Name' => 'AlwaysActive_0', 'Data' => { 'EquippedTool' => 'Rosary Magnet', 'IsUnlocked' => false })
    end

    it 'adds a slot when none is empty' do
      tools.add(save, 'Compass')
      expect(tools.add(save, 'Magnetite Brooch')).to eq(:success)
      expect(tools.slots(save).map { |entry| entry['Name'] }).to eq(%w[AlwaysActive_0 AlwaysActive_1])
      expect(tools.active_tools(save)).to eq(['Compass', 'Rosary Magnet'])
    end

    it 'creates the slot list in a save that has none' do
      save['playerData'].delete('ExtraToolEquips')
      expect(tools.add(save, 'Compass')).to eq(:success)
      expect(tools.active_tools(save)).to eq(['Compass'])
    end

    it 'leaves the game\'s own slots alone' do
      before = Marshal.load(Marshal.dump(game_entry))
      tools.add(save, 'Compass')
      tools.add(save, 'Magnetite Brooch')
      tools.clear(save)
      expect(game_entry).to eq(before)
    end

    it 'does not add a tool twice' do
      tools.add(save, 'Compass')
      expect(tools.add(save, 'compass')).to eq(:already_active)
      expect(tools.active_tools(save)).to eq(['Compass'])
    end

    it 'needs --force for tools that are not owned or not supported' do
      expect(tools.add(save, 'Shard Pendant')).to eq(:not_owned)
      expect(tools.add(save, 'Silk Spear')).to eq(:not_supported)
      expect(tools.add(save, 'Not A Tool')).to eq(:no_tool)
      expect(tools.active_tools(save)).to be_empty

      expect(tools.add(save, 'Shard Pendant', force: true)).to eq(:success)
      expect(tools.add(save, 'Silk Spear', force: true)).to eq(:success)
      expect(tools.add(save, 'Not A Tool', force: true)).to eq(:no_tool)
    end

    it 'stops when every slot is in use' do
      known = tools.known_tools
      tools::SLOT_COUNT.times { |i| expect(tools.add(save, known[i], force: true)).to eq(:success) }
      expect(tools.add(save, known[tools::SLOT_COUNT], force: true)).to eq(:no_free_slot)
      expect(tools.slots(save).length).to eq(tools::SLOT_COUNT)
    end
  end

  describe '.remove' do
    it 'empties the slot and keeps it' do
      tools.add(save, 'Compass')
      expect(tools.remove(save, 'compass')).to eq(:success)
      expect(entries.first).to eq('Name' => 'AlwaysActive_0', 'Data' => { 'EquippedTool' => '', 'IsUnlocked' => false })
    end

    it 'returns the save to how it was after an add' do
      tools.add(save, 'Magnetite Brooch')
      tools.remove(save, 'Magnetite Brooch')
      expect(save).to eq(build_save)
    end

    it 'reports tools that are not always active' do
      expect(tools.remove(save, 'Compass')).to eq(:not_active)
      expect(tools.remove(save, 'Not A Tool')).to eq(:no_tool)
    end

    it 'removes tools by name even when silkedit does not know them' do
      entries.first['Data']['EquippedTool'] = 'Some Future Tool'
      expect(tools.remove(save, 'some future tool')).to eq(:success)
    end
  end

  describe '.clear' do
    it 'empties every always-active slot and counts the tools removed' do
      tools.add(save, 'Compass')
      tools.add(save, 'Magnetite Brooch')
      expect(tools.clear(save)).to eq(2)
      expect(tools.active_tools(save)).to be_empty
      expect(tools.clear(save)).to eq(0)
    end
  end
end
